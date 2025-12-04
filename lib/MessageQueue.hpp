#pragma once

// Please don't enable/disable both
#define MESSAGE_QUEUE_MUTEX 0
#define MESSAGE_QUEUE_LOCKFREE 1



#if defined(MESSAGE_QUEUE_MUTEX) && MESSAGE_QUEUE_MUTEX

#include <deque>
#include <mutex>
#include <condition_variable>
#include <atomic>

#include "../lib/PixelPair.hpp"



/**
* @brief Implements a thread-safe message queue for passing PixelPair messages between threads.
* It uses mutexes and condition variables to ensure safe access to the queue.
*/
template <typename T> 
class MessageQueue
{
private:
	mutable std::mutex m_mutex;
	std::condition_variable m_condition;
	std::deque<T> m_messageQueue;
	std::atomic<bool> m_isRunning;

public:
	/**
	* @brief Default constructor for MessageQueue. Initializes running state to true.
	*/
	MessageQueue() :
		m_isRunning(true)
	{
	}

	~MessageQueue()
	{
		stop();
		m_messageQueue.clear();
	}

	/**
	* @brief Adds a PixelPair message to the queue.
	* @param The message to be added to the queue.
	*/
	void pushMessage(T&& message)
	{
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_messageQueue.emplace_back( message );
		}
		m_condition.notify_one();
	}
	
	/**
	* @brief Pops a PixelPair message from the queue.
	* @return The popped PixelPair message.
	*/
	T popMessage()
	{
		std::unique_lock<std::mutex> lock(m_mutex);
		m_condition.wait(lock, [&]() {
			return !m_messageQueue.empty() || !m_isRunning;
		});

		if (!m_isRunning && m_messageQueue.empty())
			return T();

		T message = std::move(m_messageQueue.front());
		m_messageQueue.pop_front();

		return message;
	}

	/**
	* @brief Sets the running state to false and notifies all waiting threads.
	*/
	void stop()
	{
		m_isRunning.store(false, std::memory_order_release);
		m_condition.notify_all();
	}

	/**
	* @brief Checks if the queue is empty.
	* @return True if the queue is empty, false otherwise.
	*/
	bool isEmpty() const
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		return m_messageQueue.empty();
	}

	/**
	* @brief Get the current number of messages in the queue.
	* @return The number of messages currently in the queue.
	*/
	size_t size() const
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		return m_messageQueue.size();
	}
};

#endif // MESSAGE_QUEUE_MUTEX


#if defined(MESSAGE_QUEUE_LOCKFREE) && MESSAGE_QUEUE_LOCKFREE

#include <atomic>
#include <memory>

#include "../lib/PixelPair.hpp"


template <typename T>
class MessageQueue
{
private:

	/**
	* Node structure for the lock-free message queue.
	*/
    struct Node
    {
        std::shared_ptr<T> _data;
        std::atomic<Node*> _next;

		/**
		* @brief Default constructor for Node.
		*/
		Node() : 
			_data(nullptr), 
			_next(nullptr) 
		{}

		/**
		* @brief Parameterized constructor for Node.
		*/
        Node(T const& data) : 
            _data(std::make_shared<T>(data))
        {}
    };

    std::atomic<Node*> m_head;
    std::atomic<Node*> m_tail;

    std::atomic<bool> m_isRunning;
    std::atomic<size_t> m_size;


	// Memory pool for reusing nodes
	std::atomic<Node*> m_memoryPoolList;
	static constexpr size_t INITIAL_POOL_SIZE = 2048;


	/**
	* @brief Allocates a node from memory pool OR creates new Node if the pool is empty.
	* @return A pointer to the allocated node.
	*/
	Node* allocateNode()
	{
		Node* freeNode = m_memoryPoolList.load();
		while (freeNode != nullptr)
		{
			Node* nextNode = freeNode->_next.load();

			if (m_memoryPoolList.compare_exchange_weak(freeNode, freeNode->_next.load()))
			{
				freeNode->_data = nullptr;
				freeNode->_next.store(nullptr);
				return freeNode;
			}
		}

		return new Node();
	}

	/**
	* @brief Deallocates a node and sends back to memory pool.
	*/
	void deallocateNode(Node* node)
	{
		if (!node) 
			return;
		
		node->_data = nullptr;

		Node* oldHead = m_memoryPoolList.load();
		do 
		{
			node->_next.store(oldHead);
		} while (!m_memoryPoolList.compare_exchange_weak(oldHead, node));
	}

	
	/**
	* @brief Initializes the memory pool with a predefined number of nodes.
	*/
	void initializePool()
	{
		for (size_t i{ 0 }; i < INITIAL_POOL_SIZE; ++i)
		{
			Node* node{ new Node() };
			deallocateNode(node);
		}
	}

public:

	/**
	* @brief Constructor for MessageQueue.
	*/
	MessageQueue() : 
		m_head( new Node( T() ) ),
		m_tail( m_head.load() ),
		m_isRunning(true),
		m_size(0)
	{
		initializePool();
	}

	/**
	* @brief Destructor for MessageQueue.
	*/
	~MessageQueue()
	{
		stop();

		// Clean up main list
		while (Node* oldHead = m_head.load())
		{
			m_head.store(oldHead->_next.load());
			delete oldHead;
		}

		// Clean up free list
		while (Node* freeNode = m_memoryPoolList.load())
		{
			m_memoryPoolList.store(freeNode->_next.load());
			delete freeNode;
		}
	}

	/**
	* @brief Pushes a message onto the atomic linked list.
	* @param message The message to be pushed.
	*/
	void pushMessage(const T& message)
	{
		if (!m_isRunning.load(std::memory_order_acquire))
			return;

		Node* newNode = allocateNode();
		newNode->_data = std::make_shared<T>(message);

		Node* prevTail = m_tail.exchange(newNode);
		prevTail->_next.store(newNode);

		m_size.fetch_add(1);
	}

	/**
	* @brief Pops a message from the atomic linked list.
	* @return A shared pointer to the popped message, or nullptr if the queue is empty.
	*/
	std::shared_ptr<T> popMessage()
	{
		if (!m_isRunning.load() && m_size.load() == 0)
			return nullptr;

		Node* head = m_head.load();
		Node* next = head->_next.load();

		if (next == nullptr)
			return nullptr;

		if ( m_head.compare_exchange_strong(head, next) )
		{
			std::shared_ptr<T> result = next->_data;
			
			deallocateNode(head);

			m_size.fetch_sub(1);
			return result;
		}

		return nullptr;
	}


	/**
	* @brief Stops the message queue.
	*/
	void stop()
	{
		m_isRunning.store(false, std::memory_order_release);
	}


	/**
	* @brief Checks if the message queue is empty.
	* @return True if the queue is empty, false otherwise.
	*/
	bool isEmpty() const
	{
		return m_size.load(std::memory_order_acquire) == 0;
	}


	/**
	* @brief Gets the current size of the message queue.
	* @return The number of messages currently in the queue.
	*/
	size_t size() const
	{
		return m_size.load(std::memory_order_acquire);
	}


	/**
	* @brief Checks if the message queue is running.
	* @return True if the queue is running, false otherwise.
	*/
	bool isRunning() const
	{
		return m_isRunning.load(std::memory_order_acquire);
	}
};


#endif // MESSAGE_QUEUE_LOCKFREE
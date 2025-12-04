#pragma once

#include <memory>

#include "../lib/MessageQueue.hpp"

class PipelineHandler;

/**
* @brief 
* Abstract base class to derive all blocks of the process pipeline from.
* Consists of pure virtual functions that need to be implemented by derived classes.
*/
class RootBlock
{
protected:
	PipelineHandler* pipeLineHandler = nullptr;

	/**
	* @brief
	* Processing time for the block provided by user in nanoseconds.
	*/
	int m_processTime;

	/**
	* @brief
	* Flag indicating whether the block is currently running.
	*/
	std::atomic<bool> m_isRunning;

	/**
	* @brief
	* Input message queue for the block.
	*/
	std::shared_ptr<MessageQueue<PixelPair>> m_inputQueue;

	/**
	* @brief
	* Output message queue for the block.
	*/
	std::shared_ptr<MessageQueue<PixelPair>> m_outputQueue;

public:
	/**
	* @brief Protected constructor to prevent direct instantiation
	*/
	explicit RootBlock(int processTime) :
		m_processTime(processTime),
		m_isRunning(true)
	{
	}

	/**
	* @brief Pure virtual function to run the block.
	*/
	virtual void run() = 0;
	
	/**
	* @brief Pure virtual function to stop the block.
	*/
	virtual void stop()
	{
		m_isRunning.store(false, std::memory_order_release);
	}

	/**
	* @brief Pure virtual function to set the input queue for the block.
	*/
	virtual void setInputQueue(std::shared_ptr<MessageQueue<PixelPair>> inQueue) = 0;

	/**
	* @brief Pure virtual function to set the output queue for the block.
	*/
	virtual void setOutputQueue(std::shared_ptr<MessageQueue<PixelPair>> outQueue) = 0;
	
	/**
	* @brief Pure virtual function to provide a reference to PipelineHandler.
	*/
	virtual void setPipelineHandler(PipelineHandler *handler)
	{
		pipeLineHandler = handler;
	}

	/**
	* @brief Virtual destructor for RootBlock.
	*/
	virtual ~RootBlock() = default;
};
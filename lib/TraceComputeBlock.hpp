#pragma once


#include <iostream>
#include <unordered_map>
#include <unordered_set>
#include <atomic>
#include <mutex>
#include <vector>
#include <thread>
#include <chrono>


#include "../lib/RootBlock.hpp"


/**
* @brief Struct to hold label information.
* Contains size of label and its bounding box coordinates.
*/
struct alignas(32) LabelInfo
{
	unsigned int labelSize = 0;
	int minX = INT32_MAX;
	int minY = INT32_MAX;
	int maxX = INT32_MIN;
	int maxY = INT32_MIN;

	int padding = 0; // Padding to ensure 16-byte alignment
};



/**
* @brief TraceComputeBlock class
* Derived from RootBlock, this class processes pixel pairs to compute labels,
* merges labels, and recycles dead labels.
* It maintains a queue for label recycling and handles label information updates.
*/
class TraceComputeBlock : public RootBlock
{
private:
	int m_numOfColumns;
	int m_currentRowIndex;

	std::mutex m_mutex;
	
	
	std::vector<uint16_t> m_deadLabels;
	std::vector<std::pair<uint16_t, uint16_t>> m_labelMergeQueue;
	std::unordered_map<uint16_t, LabelInfo> m_labelInfoMap;
	std::unordered_map<uint16_t, int> m_lastSeenRow;
	std::unordered_set<uint16_t> m_recycledLabels;

	// Queue for recycling labels
	std::shared_ptr<MessageQueue<uint16_t>> m_recycleLabelQueue;

	

	/**
	* @brief Update label information.
	* @param label The label ID.
	* @param x The x-coordinate.
	* @param y The y-coordinate.
	*/
	inline void updateLabelInfo(uint16_t, int, int);

	/**
	* @brief Handle label merge notifications.
	* @param label1 The first label ID.
	* @param label2 The second label ID.
	*/
	void handleLabelMerge(uint16_t, uint16_t);

	/**
	* @brief This function processes any pending label merge notifications.
	*/
	void processMergeNotifications();

	/**
	* @brief Accumulate dead labels for recycling.
	* @param row The current row index.
	*/
	void accumulateDeadLabels(int);

	/**
	* @brief Recycle a label by adding it to the recycle queue.
	* @param label The label ID to recycle.
	*/
	void recycleLabel(uint16_t);

	/**
	* @brief Print label information for a specific label.
	* @param label The label ID.
	*/
	void emitLabelInfo(uint16_t);


public:
	/**
	* @brief Constructor for TraceComputeBlock.
	* @param numOfColumns The number of columns in the image.
	* @param currentRowIndex The current row index being processed.
	* @param recycleLabelQueue The queue for recycling labels.
	*/
	TraceComputeBlock(int, int, std::shared_ptr<MessageQueue<uint16_t>>);
	~TraceComputeBlock() = default;

	/**
	* @brief This function processes incoming pixel pairs and updates label information.
	*/
	void run() override;


	/**
	* @brief Sets the input queue for the block.
	*/
	void setInputQueue(std::shared_ptr<MessageQueue<PixelPair>> inQueue) override;

	/**
	* @brief Sets the output queue for the block.
	*/
	void setOutputQueue(std::shared_ptr<MessageQueue<PixelPair>> outQueue) override;

};
#pragma once

#include <iostream>
#include <vector>
#include <array>
#include <atomic>
#include <chrono>
#include <mutex>


#include "../lib/RootBlock.hpp"

/**
* @brief
* Independent block that implements connected component labelling algorithm
* using a union-find data structure. 
*/
class LabelBlock : public RootBlock
{
private:
	int m_numOfColumns;
	int m_equivalenceCount;
	int m_neighbourCount;
	uint16_t m_nextLabel;

	PixelPair m_resultPair;

	std::vector<uint16_t> m_previousRow;
	std::vector<uint16_t> m_currentRow;

	std::vector<uint16_t> m_availableRecycledLabels;
	std::vector<uint16_t> m_labelEquivalenceKey;
	std::vector<uint16_t> m_labelEquivalenceValue;

	// Temporary storage for neighbours in the current row
	std::array<uint16_t, 4> m_tempNeighbours;

	// Queue for label recycling, feedback from Tracing & Computation Block
	std::shared_ptr<MessageQueue<uint16_t>> m_recycleLabelQueue;

	std::mutex m_mutex;
	
	// Queue for recycling labels
	std::thread t_recycleLabelThread;


	/**
	* @brief Finds the root label for a given label using path compression.
	*/
	inline uint16_t findRootLabel(uint16_t);

	/**
	* @brief Merges two labels into one, updating the equivalence mapping.
	*/
	void updateUnionLabels(uint16_t, uint16_t);

	/**
	* @brief Sends a notification about a label merge.
	* @param mergedLabel The label that was merged.
	* @param targetLabel The label that was the target of the merge.
	*/
	void sendMergeNotification(uint16_t mergedLabel, uint16_t targetLabel);

	/**
	* @brief Finds the index of a label in the equivalence table.
	* @param label The label ID to find.
	* @return The index of the label in the equivalence table, or -1 if not found.
	*/
	int findEquivalenceIndex(uint16_t) const;

	/**
	* @brief Adds a new equivalence mapping between two labels.
	*/
	void addNewEquivalence(uint16_t, uint16_t);

	/**
	* @brief Compacts the equivalence table by removing unused entries.
	* This function iterates through the equivalence table and removes any entries
	* that are no longer needed, reducing memory usage.
	*/
	void compactEquivalenceTable();

	/**
	* @brief Gets recycled label data from Tracing & Computation Block
	*/
	void getRecycledLabels();

public:
	/**
	* @brief Constructor for LabelBlock.
	* @param numOfColumns The number of columns in the image.
	* @param currentRowIndex The current row index being processed.
	* @param recycleLabelQueue The queue for recycling labels.
	*/
	LabelBlock(int, int, std::shared_ptr<MessageQueue<uint16_t>>);
	~LabelBlock();

	
	/**
	* @brief This function processes incoming pixel pairs and updates label information.
	*/
	void run() override;

	/**
	* @brief Processes the labels in the current row and returns a PixelPair with the results.
	* @return PixelPair containing labels for the current row.
	*/
	PixelPair processLabels(PixelPair&, int&);

	/**
	* @brief Gets a new label ID.
	* @return A new label ID.
	*/
	uint16_t getNewLabel();

	/**
	* @brief Sets the input queue for the block.
	*/
	void setInputQueue(std::shared_ptr<MessageQueue<PixelPair>> inQueue) override;

	/**
	* @brief Sets the output queue for the block.
	*/
	void setOutputQueue(std::shared_ptr<MessageQueue<PixelPair>> outQueue) override;
};
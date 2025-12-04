#pragma once


#include <variant>
#include <memory>

#include "../lib/DataGenerationBlock.hpp"
#include "../lib/FilterThreshold.hpp"
#include "../lib/LabelBlock.hpp"
#include "../lib/TraceComputeBlock.hpp"


/**
* @brief 
* Handles order and execution of all blocks present in the data processing pipeline.
* Handles the creation, management and deletion of blocks and respective threads.
*/
class PipelineHandler
{
private:
	int m_numberOfColumns;
	int m_processTime;
	int m_thresholdValue;
	int m_testMode;

	std::atomic<bool> m_globalStopRequest;
	std::atomic<bool> m_globalStopped;
	std::mutex m_globalStopMutex;

	/**
	* @brief Vector containing threads for each block in the pipeline.
	*/
	std::vector<std::thread> m_threadPool;

	/**
	* @brief This vector contains the sequence of blocks to be executed,
	* which can be hardcoded or read from a config/text file.
	*/
	std::vector<std::string> m_blockSequence;
	
	/**
	* @brief This vector contains the message queues that connect the blocks in the pipeline in order of execution.
	*/
	std::vector<std::variant<
		std::shared_ptr<MessageQueue<PixelPair>>,
		std::shared_ptr<MessageQueue<uint16_t>>>> m_queueSequence;
	
	/**
	* @brief This vector contains the blocks that are part of the pipeline in order of execution.
	*/
	std::vector<std::shared_ptr<RootBlock>> m_pipelineBlocks;

	/**
	* @brief Initializes the block sequence with the names of the blocks in the pipeline.
	*/
	void initBlockSequence();
	
	/**
	* @brief Initializes the message queues that connect the blocks in the pipeline.
	*/
	void initMessageQueues();
	
	/**
	* @brief Initializes the blocks in pipeline based on provided block sequence and message queues.
	*/
	void initBlocks();

	/**
	* @brief Adds a block to the pipeline.
	* 
	* @param Block Pointer to the block to be added.
	*/
	void addBlock(std::shared_ptr<RootBlock> );
	

public:
	/**
	* @brief Constructor for PipelineHandler. Initializes the pipeline with
	* commonly required parameters for all blocks.
	*/
	PipelineHandler(int, int, int, int);

	/**
	* @brief Destructor for PipelineHandler.
	*/
	~PipelineHandler() = default;
	
	
	/**
	* @brief Checks whether a global stop request has been made by any block.
	*/
	bool getGlobalStopRequest() const;

	/**
	* @brief Checks whether a global stop request has been made by any block.
	*/
	void setGlobalStopRequest();

	/**
	* @brief Runs all blocks in the pipeline.
	*/
	void startPipeline();
	
	/**
	* @brief Stops all blocks in the pipeline.
	*/
	void stopPipeline();

};
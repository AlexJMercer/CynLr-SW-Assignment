#pragma once


#include <functional>
#include <chrono>


#include "../lib/RootBlock.hpp"
#include "../lib/PixelPair.hpp"

#include "../lib/Pipeline.hpp"
#include "../lib/RandomNumberGenerator.hpp"
#include "../lib/CSVTest.hpp"



/**
* @brief
* The first block of the pipeline. Simulates generation of pixel pairs.
* Can either get data from CSVTest class or RandomNumberGenerator class.
*/
class DataGenerationBlock : public RootBlock
{
private:
	int m_counter;
	int m_numberOfColumns;
	int m_testMode;


	std::unique_ptr<CSVTest> m_csvTest;
	std::unique_ptr<RandomNumberGenerator> m_randomNumberGenerator;
	std::function<PixelPair()> functionPtr;

public:
	/**
	* @brief Default constructor for DataGenerationBlock.
	* 
	* @param numOfColumns Number of columns in the pixel data.
	* @param outputQueue Reference to the output message queue.
	* @param processTime Time interval for processing in microseconds.
	* @param testMode Mode of operation (0 for normal, 1 for test).
	* 
	* @details 
	* Dynamically allocates either a CSVTest or RandomNumberGenerator object based on the testMode.
	*/
	DataGenerationBlock(int, int, int);
	~DataGenerationBlock() = default;

	/**
	* @brief Constantly generates data and pushes to the output queue.
	* 
	* @details
	* Runs in an infinite loop and gets pixel pairs from either the CSVTest or RandomNumberGenerator class, 
	* based on the testMode flag passed.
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
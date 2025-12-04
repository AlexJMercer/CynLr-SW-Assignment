#pragma once


#include <iostream>
#include <cerrno>
#include <fstream>

#include <vector>
#include <array>

#include <thread>
#include <atomic>
#include <mutex>

#include <chrono>


#include "../lib/Pipeline.hpp"
#include "../lib/RootBlock.hpp"



/**
* @brief Implements a convolutional filter over pixel pairs and applies a dynamic threshold value.
*/
class FilterThreshold : public RootBlock
{
private:
	uint8_t m_thresholdValue;
	int m_colCounter;
	int m_computeCounter;
	int m_numberOfColumns;

	std::vector<uint8_t> m_slidingPixelBuffer;
	std::array<double, 9> m_convolutionalFilter;

	std::chrono::high_resolution_clock::time_point m_startTime;

	std::thread t_safeCopyThread;
	std::thread t_computeThread;
	std::mutex m_slidingBufferMutex;
	std::condition_variable m_slidingBufferCondition;

	/**
	* @brief Worker thread function to safely copy pixel pairs from the input queue to the sliding buffer.
	*/
	//void safeCopyWorker();

	/**
	* @brief Worker thread function to compute the convolutional filter and apply the threshold.
	*/
	//void computeWorker();

	/**
	* @brief Applies a convolutional filter to the pixel pair at the specified index.
	* @param centerIdx Index of the pixel to apply the filter on, which is the 5th pixel in the Sliding Window.
	* @return Filtered value (0 or 1) based on the threshold value.
	*/
	inline uint8_t applyConvolutionalFilter(uint8_t);

	/**
	* @brief Checks if we have enough pixels in the buffer to process
	* @return true if convolution can be applied, false otherwise
	*/
	bool canProcessPixels() const;

	/**
	* @brief Loads the convolutional filter coefficients from a file.
	* @param filter Reference to an array where the coefficients will be stored.
	*/
	void loadFilterCoefficientsFromFile(std::array<double, 9>& );


public:
	/**
	* @brief Constructor for FilterThreshold.
	* 
	* @param numOfColumns Number of columns in the pixel data.
	* @param thresholdVal Initial threshold value.
	* @param processTime Time interval for processing in microseconds.
	* @param inQueue Reference to the input message queue.
	* @param outQueue Reference to the output message queue.
	*/
	FilterThreshold(int, int, int);
	~FilterThreshold();

	/**
	* @brief Runs main logic of the block (single threaded unfortunately).
	*/
	void run() override;

	/**
	* @brief Sets running state to false and notifies both worker threads to stop.
	*/
	void stop() override;

	/**
	* @brief Updates the threshold value dynamically.
	* @param newThreshold New threshold value to be set.
	*/
	void updateThresholdValue(int);

	/**
	* @brief Sets the input queue for the block.
	*/
	void setInputQueue(std::shared_ptr<MessageQueue<PixelPair>> inQueue) override;

	/**
	* @brief Sets the output queue for the block.
	*/
	void setOutputQueue(std::shared_ptr<MessageQueue<PixelPair>> outQueue) override;
};
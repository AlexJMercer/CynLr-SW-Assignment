
#include "../lib/DataGenerationBlock.hpp"


DataGenerationBlock::DataGenerationBlock(int numberOfColumns, int processTime, int testMode) : 
	RootBlock(processTime),
	m_counter(0),
	m_numberOfColumns(numberOfColumns),
	m_testMode(testMode)
{
	if ( m_testMode )				// Use CSVTest class
	{
		m_csvTest = std::make_unique<CSVTest>("./data/test.csv", m_numberOfColumns);
		functionPtr = [this]() {
			return m_csvTest->readTwoPixelsFromCSV();
		};
	}
	else							// Use RNG Class
	{
		m_randomNumberGenerator = std::make_unique<RandomNumberGenerator>(/*Optional Args: min, max, seed*/);
		functionPtr = [this]() {
			return m_randomNumberGenerator->getRandomNumberPair();
		};
	}
}




void DataGenerationBlock::run()
{
    while ( m_isRunning )
    {
        auto startTime = std::chrono::high_resolution_clock::now();

		if (m_outputQueue->size() > 2048) {
			std::this_thread::sleep_for(std::chrono::milliseconds(10));
			continue;
		}

		try
		{
			m_outputQueue->pushMessage( functionPtr() );
		}
		catch (const std::out_of_range& exc)
		{
			std::cout << "Exception handled: " << exc.what() << std::endl;
			pipeLineHandler->setGlobalStopRequest();
			std::this_thread::sleep_for(std::chrono::milliseconds(500));
		}
		catch (const std::exception& exc)
		{
			std::cout << "Exception handled: " << exc.what() << std::endl;
			pipeLineHandler->setGlobalStopRequest();
		}

		auto processingTime = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::high_resolution_clock::now() - startTime);
		//std::cout << "Processing time: " << processingTime.count() << " ns\n";

		if (processingTime.count() < m_processTime)
		{
			std::this_thread::sleep_for(std::chrono::nanoseconds(m_processTime - processingTime.count()));
		}
    }
}




void DataGenerationBlock::setInputQueue(std::shared_ptr<MessageQueue<PixelPair>> inQueue)
{
	// Empty Function
	// Not applicable for DataGenerationBlock
}



void DataGenerationBlock::setOutputQueue(std::shared_ptr<MessageQueue<PixelPair>> outQueue)
{
	m_outputQueue = outQueue;
}










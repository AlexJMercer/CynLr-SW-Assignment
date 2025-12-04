
#include "../lib/FilterThreshold.hpp"



FilterThreshold::FilterThreshold(int numOfColumns, int thresholdVal, int processTime) :
	RootBlock(processTime),
	m_thresholdValue(static_cast<uint8_t>(thresholdVal)),
	m_numberOfColumns(numOfColumns),
	m_colCounter(4),
	m_computeCounter(4),
	m_slidingPixelBuffer(numOfColumns + 8, 1),
	m_convolutionalFilter()
{
	//t_safeCopyThread = std::thread(&FilterThreshold::safeCopyWorker, this);
	//t_computeThread = std::thread(&FilterThreshold::computeWorker, this);

	// Load the convolutional filter coefficients from txt file if needed
	loadFilterCoefficientsFromFile(m_convolutionalFilter);

}



FilterThreshold::~FilterThreshold()
{
	/*if (t_safeCopyThread.joinable())
		t_safeCopyThread.join();

	if (t_computeThread.joinable())
		t_computeThread.join();*/
}



void FilterThreshold::loadFilterCoefficientsFromFile(std::array<double, 9>& filter)
{
	try 
	{
		std::ifstream filterFile("./data/convolutional_filter.txt");
		
		if (filterFile.is_open())
		{
			for (int i{ 0 }; i < 9; ++i)
			{
				if (!(filterFile >> filter[i]))
				{
					throw std::runtime_error("Error: Failed to read filter coefficient " + std::to_string(i) + " from file.");
				}
				std::cout << "Filter Coefficient " << i << ": " << filter[i] << std::endl;
			}
			std::cout << std::endl;
			filterFile.close();
		}
		else
		{
			throw std::runtime_error("Error: Could not open convolutional filter file.");
			std::cout << "Using default filter coefficients instead." << std::endl;

			filter = { 
				0.00025177,
				0.008666992,
				0.078025818,
				0.24130249,
				0.343757629,
				0.24130249,
				0.078025818,
				0.008666992,
				0.000125885 
			};
		}

		std::cout << std::endl;
	}
	catch (const std::exception& e)
	{
		std::cerr << "Exception: " << e.what() << std::endl;
		pipeLineHandler->setGlobalStopRequest();
	}
}



bool FilterThreshold::canProcessPixels() const
{
	// At least 9 pixels (4 + center + 4) required to apply convolution
	int availablePixels;

	if (m_colCounter > m_computeCounter)
	{
		availablePixels = m_colCounter - m_computeCounter;
	}
	else
	{
		// If compute counter has wrapped around, calculate available pixels accordingly
		availablePixels = (m_numberOfColumns + 4 - m_computeCounter) + (m_colCounter - 4);
	}

	return availablePixels >= 6;
}




void FilterThreshold::run()
{
	PixelPair inputPair;
	PixelPair outputPair;

	while ( m_isRunning )
	{
		auto startTime = std::chrono::high_resolution_clock::now();

		try
		{
			auto messagePtr = m_inputQueue->popMessage();

			if (!messagePtr)
			{
				std::this_thread::sleep_for(std::chrono::milliseconds(5));
				continue;
			}

			inputPair = *messagePtr;

			if ( !m_isRunning || (inputPair._pixel.first == 0 && inputPair._pixel.second == 0) )
				break;

			m_slidingPixelBuffer[ m_colCounter++ ] = inputPair._pixel.first;
			m_slidingPixelBuffer[ m_colCounter++ ] = inputPair._pixel.second;

			if (m_colCounter >= m_numberOfColumns + 4)
			{
				m_colCounter = 4;
			}

			if ( canProcessPixels() )
			{
				outputPair._pixel.first = applyConvolutionalFilter( m_computeCounter++ );
				outputPair._pixel.second = applyConvolutionalFilter( m_computeCounter++ );

				if (m_computeCounter >= m_numberOfColumns + 4)
				{
					m_computeCounter = 4;
				}

				m_outputQueue->pushMessage( std::move(outputPair) );
			}
		}
		catch (...)
		{
			throw std::runtime_error("Error: Unknown error while processing pixels.");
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


/**
* 
* Worker thread functions for safe copying and computation
* Commented out due to implementation flaw, maybe because of improper logic or race conditions.
* 
void FilterThreshold::safeCopyWorker()
{
	thread_local PixelPair pixelPair;

	while (m_isRunning)
	{
		if (!m_isRunning && pixelPair._pixel.first == 0 && pixelPair._pixel.second == 0)
			break;

		pixelPair = std::move(m_inputQueue->popMessage());

		std::cout << "Received | Result1: " << static_cast<int>(pixelPair._pixel.first)
			<< ", Result2: " << static_cast<int>(pixelPair._pixel.second) << std::endl;

		{
			std::lock_guard<std::mutex> lock(m_slidingBufferMutex);

			m_slidingPixelBuffer[ m_colCounter++ ] = pixelPair._pixel.first;
			m_slidingPixelBuffer[ m_colCounter++ ] = pixelPair._pixel.second;


			if (m_colCounter >= m_numberOfColumns + 4)
			{
				m_colCounter = 4;
			}
		}
		m_slidingBufferCondition.notify_one();
	}
}




void FilterThreshold::computeWorker()
{
	thread_local PixelPair pixelPair;
	
	while ( m_isRunning )
	{
		std::unique_lock<std::mutex> lock(m_slidingBufferMutex);
		
		m_slidingBufferCondition.wait(lock, [this]() {
			return (m_colCounter >= std::max(9, m_computeCounter + 2)) || !m_isRunning;
		});
		
		if ( !m_isRunning )
			break;

		while ( m_colCounter <= m_computeCounter )
		{
			pixelPair._pixel.first = applyConvolutionalFilter( m_computeCounter++ );
			pixelPair._pixel.second = applyConvolutionalFilter( m_computeCounter++ );
		}
		
		m_outputQueue->pushMessage( std::move(pixelPair) );
		
		lock.unlock();
		
		std::cout << "Processed | Result1: " << static_cast<int>(pixelPair._pixel.first)
			<< ", Result2: " << static_cast<int>(pixelPair._pixel.second) << std::endl;
	}
}
*/



uint8_t FilterThreshold::applyConvolutionalFilter(uint8_t centerIdx)
{
	double result{ 0.0 };

	for (int idx{ centerIdx - 4 }, jdx{ 0 }; idx <= (centerIdx + 4); )
		result += static_cast<double>( m_slidingPixelBuffer[ idx++ ] ) * m_convolutionalFilter[ jdx++ ];
	
	return ( static_cast<uint8_t>(result) >= m_thresholdValue ) ? 1 : 0;
}



void FilterThreshold::updateThresholdValue(int thresholdValue)
{
	m_thresholdValue = static_cast<uint8_t>(thresholdValue);
}



void FilterThreshold::stop()
{
	m_isRunning.store(false, std::memory_order_release);
	m_slidingBufferCondition.notify_all();
}



void FilterThreshold::setInputQueue(std::shared_ptr<MessageQueue<PixelPair>> inQueue)
{
	m_inputQueue = inQueue;
}



void FilterThreshold::setOutputQueue(std::shared_ptr<MessageQueue<PixelPair>> outQueue)
{
	m_outputQueue = outQueue;
}
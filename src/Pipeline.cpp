
#include "../lib/Pipeline.hpp"



PipelineHandler::PipelineHandler(int numOfColumns, int processTime, int thresholdValue, int testMode) :
	m_numberOfColumns(numOfColumns),
	m_processTime(processTime),
	m_thresholdValue(thresholdValue),
	m_testMode(testMode),
	m_globalStopRequest(false),
	m_globalStopped(false)
{
	initBlockSequence();
	initMessageQueues();
	initBlocks();
}



void PipelineHandler::initBlockSequence() 
{
	// Read from a file if needed
	std::ifstream file("./data/pipeline_order.txt");
	
	std::string line;
	while ( std::getline(file, line) )
	{
		m_blockSequence.push_back(line);
	}
}




void PipelineHandler::initMessageQueues()
{
	// For N blocks, we need N queues
	// So for 4 Blocks, 3 Queues will be of type PixelPair, and 1 of type uint16_t
	for (int iter{ 0 }; iter < m_blockSequence.size() - 1; ++iter)
	{
		m_queueSequence.push_back(std::make_shared<MessageQueue<PixelPair>>());
	}

	// The last block (Tracing & Computation) feeds back into the Labelling block,
	// hence we create an additional queue for it, and push it to the queue sequence vector.
	m_queueSequence.push_back(std::make_shared<MessageQueue<uint16_t>>());	
}



void PipelineHandler::initBlocks()
{
	auto* recycleQueuePtr = std::get_if<std::shared_ptr<MessageQueue<uint16_t>>>(&m_queueSequence.back());
	if ( !recycleQueuePtr || !(*recycleQueuePtr) )
		throw std::runtime_error("Recycle label queue is missing or invalid.");

	
	for (int iter{ 0 }; iter < m_blockSequence.size(); ++iter)
	{
		std::shared_ptr<RootBlock> tempBlock;
		const std::string& name = m_blockSequence[ iter ];

		// Block creation with optional recycle queue
		if (name == "Data Generation Block")
		{
			tempBlock = std::make_shared<DataGenerationBlock>(m_numberOfColumns, m_processTime, m_testMode);
		}
		else if (name == "Filtering & Threshold Block")
		{
			tempBlock = std::make_shared<FilterThreshold>(m_numberOfColumns, m_thresholdValue, m_processTime);
		}
		else if (name == "Labeling Block")
		{
			tempBlock = std::make_shared<LabelBlock>(m_numberOfColumns, m_processTime, *recycleQueuePtr);
		}
		else if (name == "Tracing & Computation Block")
		{
			tempBlock = std::make_shared<TraceComputeBlock>(m_numberOfColumns, m_processTime, *recycleQueuePtr);
		}
		else
		{
			throw std::invalid_argument("Unknown block: " + name);
		}

		// Assign the PipelineHandler to the block
		tempBlock->setPipelineHandler(this);

		// Now we assign the Message Queues
		if ( iter )
		{
			if ( auto* queuePtr = std::get_if<std::shared_ptr<MessageQueue<PixelPair>>>(&m_queueSequence[ iter - 1 ]) )
			{
				tempBlock->setInputQueue(*queuePtr);
			}
			else
			{
				throw std::runtime_error("Fatal error occurred during placing Message Queues.");
				setGlobalStopRequest();
			}
		}

		if ( iter < m_blockSequence.size() - 1 )
		{
			if ( auto* queuePtr = std::get_if<std::shared_ptr<MessageQueue<PixelPair>>>(&m_queueSequence[ iter ]) )
			{
				tempBlock->setOutputQueue(*queuePtr);
			}
			else
			{
				throw std::runtime_error("Fatal error occurred during placing Message Queues.");
				setGlobalStopRequest();
			}
		}
		else
		{
			tempBlock->setOutputQueue(nullptr);
		}


		addBlock( tempBlock );
	}
}




void PipelineHandler::addBlock(std::shared_ptr<RootBlock> block)  
{
    if ( block )  
    {  
        m_pipelineBlocks.push_back( block );
    }  
    else  
    {  
        throw std::invalid_argument("Cannot add a null block to the pipeline.");  
    }  
}




bool PipelineHandler::getGlobalStopRequest() const
{
	return m_globalStopRequest.load();
}




void PipelineHandler::setGlobalStopRequest()
{
	m_globalStopRequest.store(true);
}




void PipelineHandler::startPipeline()
{
	// Once blocks are created, threads are assigned
	for (auto& block : m_pipelineBlocks)
	{
		if ( block )
		{
			m_threadPool.emplace_back(&RootBlock::run, block.get());
		}
		else
		{
			throw std::runtime_error("Encountered null block while initializing the pipeline...");
		}
	}


	// Run a thread to monitor the global stop request
	std::thread monitorThread([this]() {
		while ( !getGlobalStopRequest() )
		{
			std::this_thread::sleep_for(std::chrono::seconds(1));
		}
		stopPipeline();
	});

	// Runs independently 
	monitorThread.detach();
}




void PipelineHandler::stopPipeline()
{
	// Check if the global stop request is already set
	std::lock_guard<std::mutex> lock(m_globalStopMutex);

	// Return if pipeline is already stopped
	if ( m_globalStopped.load() )
	{
		return;
	}
	

	m_globalStopped.store(true);
	m_globalStopRequest.store(true);
	

	// Stop the message queues
	for (auto& queueVariant : m_queueSequence)
	{
		std::visit([](auto& queuePtr)
		{
			if (queuePtr)
			{
				queuePtr->stop();
			}
			else
			{
				throw std::runtime_error("Encountered null message queue while stopping the pipeline...");
			}
		}, queueVariant);
	}

	// Stop all blocks in the pipeline
	for ( auto& block : m_pipelineBlocks )
	{
		if ( block )
		{
			block->stop();
		}
		else
		{
			throw std::runtime_error("Encountered null block while stopping the pipeline...");
		}
	}

	// Wait for all threads to finish execution
	for ( auto& thread : m_threadPool )
	{
		if ( thread.joinable() )
		{
			thread.join();
		}
	}

	m_threadPool.clear();
	m_pipelineBlocks.clear();
}


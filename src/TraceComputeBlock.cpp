
#include "../lib/TraceComputeBlock.hpp"



TraceComputeBlock::TraceComputeBlock(int numOfColumns, int processTime, std::shared_ptr<MessageQueue<uint16_t>> recycleLabelQueue) :
	RootBlock(processTime),
	m_numOfColumns(numOfColumns),
	m_currentRowIndex(0),
	m_recycleLabelQueue(recycleLabelQueue)
{
	m_labelInfoMap.reserve(512);
	m_lastSeenRow.reserve(512);
	m_recycledLabels.reserve(512);
	m_labelMergeQueue.reserve(128);
}




inline void TraceComputeBlock::updateLabelInfo(uint16_t label, int row, int column)
{
	if ( !label )
		return;

	std::lock_guard<std::mutex> lock(m_mutex);

	if (m_labelInfoMap.size() > 1000) 
	{
		std::cerr << "Warning: Label map size exceeded limit, forcing cleanup" << std::endl;
		accumulateDeadLabels(row);
	}

	auto& info{ m_labelInfoMap[label] };


	if ( !info.labelSize ) 
	{
		info.minX = info.maxX = column;
		info.minY = info.maxY = row;
	}
	else 
	{
		info.minX = std::min(info.minX, column);
		info.maxX = std::max(info.maxX, column);
		info.minY = std::min(info.minY, row);
		info.maxY = std::max(info.maxY, row);
	}

	++info.labelSize;
	m_lastSeenRow[ label ] = row;
}




void TraceComputeBlock::handleLabelMerge(uint16_t mergedLabel, uint16_t targetLabel)
{
	auto mergedIt = m_labelInfoMap.find(mergedLabel);
	auto targetIt = m_labelInfoMap.find(targetLabel);

	if (mergedIt != m_labelInfoMap.end())
	{
		if (targetIt == m_labelInfoMap.end())
		{
			m_labelInfoMap[targetLabel] = mergedIt->second;
		}
		else 
		{
			auto& targetInfo = targetIt->second;
			const auto& mergedInfo = mergedIt->second;

			targetInfo.labelSize += mergedInfo.labelSize;
			targetInfo.minX = std::min(targetInfo.minX, mergedInfo.minX);
			targetInfo.maxX = std::max(targetInfo.maxX, mergedInfo.maxX);
			targetInfo.minY = std::min(targetInfo.minY, mergedInfo.minY);
			targetInfo.maxY = std::max(targetInfo.maxY, mergedInfo.maxY);
		}

		auto lastSeenIt = m_lastSeenRow.find(mergedLabel);
		if (lastSeenIt != m_lastSeenRow.end()) 
		{
			m_lastSeenRow[ targetLabel ] = std::max( m_lastSeenRow[ targetLabel ], lastSeenIt->second );
			m_lastSeenRow.erase(lastSeenIt);
		}

		m_labelInfoMap.erase(mergedIt);
	}
}




void TraceComputeBlock::processMergeNotifications()
{
	// Process pending merges
	for (const auto& merge : m_labelMergeQueue) {
		handleLabelMerge(merge.first, merge.second);
	}
	m_labelMergeQueue.clear();
}




void TraceComputeBlock::accumulateDeadLabels(int currentRow)
{
	m_deadLabels.clear();

	{
		std::lock_guard<std::mutex> lock(m_mutex);
		processMergeNotifications();

		m_deadLabels.reserve(m_lastSeenRow.size() / 4);

		for (const auto& [label, lastSeen] : m_lastSeenRow)
		{
			if (lastSeen < currentRow - 1)
			{
				m_deadLabels.push_back(label);
			}
		}
	}


	for (uint16_t label : m_deadLabels)
	{
		emitLabelInfo(label);
		recycleLabel(label);
	}

}



void TraceComputeBlock::recycleLabel(uint16_t label)
{
	// Clean up label data
	m_labelInfoMap.erase(label);
	m_lastSeenRow.erase(label);
	m_recycledLabels.insert(label);

	// Send label back to LabelBlock for reuse
	m_recycleLabelQueue->pushMessage( label );
}




void TraceComputeBlock::emitLabelInfo(uint16_t label)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	
	auto it = m_labelInfoMap.find(label);
	if (it == m_labelInfoMap.end()) 
	{
		std::cerr << "Warning: Attempting to emit info for non-existent label: " << label << std::endl;
		return;
	}

	const auto& info = it->second;

	printf("Label: %u, Size: %u, Bounds: (%d, %d, %d, %d)\n",
		label,
		info.labelSize,
		info.minX, info.maxX,
		info.minY, info.maxY
	);
}




void TraceComputeBlock::run()
{
	int colIndex{ 0 };
	thread_local PixelPair pixelPair;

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

			pixelPair = *messagePtr;

			if ( !std::strncmp("MERGE", pixelPair._metadata, 5) )
			{
				auto [ mergeLabel, targetLabel ] = pixelPair._mergedFrom;

				std::lock_guard<std::mutex> lock(m_mutex);
				m_labelMergeQueue.emplace_back(mergeLabel, targetLabel);
			}
			else
			{
				updateLabelInfo(pixelPair._pixel.first, m_currentRowIndex, colIndex++);
				updateLabelInfo(pixelPair._pixel.second, m_currentRowIndex, colIndex++);
				
				if ( colIndex >= m_numOfColumns )
				{
					colIndex = 0;
					accumulateDeadLabels( ++m_currentRowIndex );
				}
			}


		}
		catch (const std::exception& e)
		{
			std::cerr << "Error: " << e.what() << std::endl;	
		}
		

		auto processingTime = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::high_resolution_clock::now() - startTime);
		//std::cout << "Processing time: " << processingTime.count() << " ns\n";

		if (processingTime.count() < m_processTime)
		{
			std::this_thread::sleep_for(std::chrono::nanoseconds(m_processTime - processingTime.count()));
		}
	}
}



void TraceComputeBlock::setInputQueue(std::shared_ptr<MessageQueue<PixelPair>> inQueue)
{
	m_inputQueue = inQueue;
}



void TraceComputeBlock::setOutputQueue(std::shared_ptr<MessageQueue<PixelPair>> outQueue)
{
	// Does not apply
	// Could be connected to a Block to log data
}
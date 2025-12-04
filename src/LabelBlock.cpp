
#include "../lib/LabelBlock.hpp"



LabelBlock::LabelBlock(int columns, int processTime, std::shared_ptr<MessageQueue<uint16_t>> recycleLabelQueue) :
	RootBlock(processTime),
	m_numOfColumns(columns),
	m_previousRow(columns, 0),
	m_currentRow(columns, 0),
	m_labelEquivalenceKey(columns / 2, 0),
	m_labelEquivalenceValue(columns / 2, 0),
	m_equivalenceCount(0),
	m_neighbourCount(0),
	m_resultPair(),
	m_nextLabel(1),
	m_recycleLabelQueue(recycleLabelQueue)
{
	// Initialize arrays with zeroes
	m_tempNeighbours.fill(0);

	t_recycleLabelThread = std::thread(&LabelBlock::getRecycledLabels, this);
}



LabelBlock::~LabelBlock()
{
	if (t_recycleLabelThread.joinable())
		t_recycleLabelThread.join();
}



int LabelBlock::findEquivalenceIndex(uint16_t label) const
{
	auto iterator{ std::find(m_labelEquivalenceKey.begin(), m_labelEquivalenceKey.begin() + m_equivalenceCount, label) };

	if (iterator != m_labelEquivalenceKey.begin() + m_equivalenceCount)
	{
		return static_cast<int>( std::distance(m_labelEquivalenceKey.begin(), iterator) );
	}
    
	return -1;
}



void LabelBlock::addNewEquivalence(uint16_t label, uint16_t root)
{
	if ( m_equivalenceCount < m_labelEquivalenceKey.size() )
	{
		m_labelEquivalenceKey[ m_equivalenceCount ] = label;
		m_labelEquivalenceValue[ m_equivalenceCount ] = root;
		m_equivalenceCount++;
	}
	else	// Overflow handling
	{
		compactEquivalenceTable();
		if (m_equivalenceCount < static_cast<int>( m_labelEquivalenceKey.size()) ) 
		{
			addNewEquivalence(label, root);
		}
	}
}



void LabelBlock::compactEquivalenceTable()
{
	// Remove equivalences where key == value (self-references)
	int writeIndex{ 0 };

	for (int readIndex{ 0 }; readIndex < m_equivalenceCount; ++readIndex)
	{
		if ( m_labelEquivalenceKey[ readIndex ] != m_labelEquivalenceValue[ readIndex ] ) 
		{
			if ( writeIndex !=  readIndex ) 
			{
				m_labelEquivalenceKey[ writeIndex ] = m_labelEquivalenceKey[ readIndex ];
				m_labelEquivalenceValue[ writeIndex ] = m_labelEquivalenceValue[ readIndex ];
			}
			++writeIndex;
		}
	}
	m_equivalenceCount = writeIndex;
}




inline uint16_t LabelBlock::findRootLabel(uint16_t label)
{
	int index = findEquivalenceIndex(label);
	if (index == -1)
		return label;

	uint16_t& root{ m_labelEquivalenceValue[ index ] };

	if (root != label)
	{
		root = findRootLabel(root);
	}
	return root;
}



void LabelBlock::updateUnionLabels(uint16_t label1, uint16_t label2)
{
	label1 = findRootLabel(label1);
	label2 = findRootLabel(label2);

	if ( label1 != label2 ) 
	{
		int index = findEquivalenceIndex(label2);
        
		if (index != -1)
		{
			m_labelEquivalenceValue[ index ] = label1;
		}
		else
		{
			addNewEquivalence(label2, label1);
		}
		
		// Send merge notification
		sendMergeNotification(label2, label1);
	}
}

void LabelBlock::sendMergeNotification(uint16_t mergedLabel, uint16_t targetLabel)
{
	PixelPair mergeNotification{
		std::make_pair( static_cast<uint8_t>(0), static_cast<uint8_t>(0) ),
		std::make_pair( static_cast<uint8_t>(mergedLabel), static_cast<uint8_t>(targetLabel) ),
		"MERGE"
	};
	
	m_outputQueue->pushMessage( std::move(mergeNotification) );
}



PixelPair LabelBlock::processLabels(PixelPair& pixelPair, int& columnIndex)
{
	for (int iter{ 0 }; iter < 2; ++iter)
	{
		uint8_t pixelValue = (iter == 0) ? pixelPair._pixel.first : pixelPair._pixel.second;
		uint16_t label{ 0 };
		m_neighbourCount = 0;  // Reset neighbour count

		if ( pixelValue == 1 )
		{
			// Left neighbouring pixel
			if ( columnIndex > 0 && m_currentRow[ columnIndex - 1 ] != 0 )
				m_tempNeighbours[ m_neighbourCount++ ] = findRootLabel(m_currentRow[ columnIndex - 1 ]);

			// Top-Left neighbouring pixel
			if ( columnIndex > 0 && m_previousRow[ columnIndex - 1] != 0 )
				m_tempNeighbours[ m_neighbourCount++ ] = findRootLabel(m_previousRow[ columnIndex - 1 ]);

			// Top neighbouring pixel
			if ( m_previousRow[ columnIndex ] != 0 )
				m_tempNeighbours[ m_neighbourCount++ ] = findRootLabel(m_previousRow[ columnIndex ]);

			// Top-Right neighbouring pixel
			if ( columnIndex < (m_numOfColumns - 1) && m_previousRow[ columnIndex + 1 ] != 0 )
				m_tempNeighbours[ m_neighbourCount++ ] = findRootLabel(m_previousRow[ columnIndex + 1 ]);

		
			if ( m_neighbourCount == 0 )	// When no neighbours, assign new labels
			{
				label = getNewLabel();
				addNewEquivalence(label, label);
			}
			else							// Else combine labels
			{
				label = m_tempNeighbours[0];
				for (int iter = 1; iter < m_neighbourCount; ++iter)
				{
					updateUnionLabels(label, m_tempNeighbours[ iter ]);
				}
			}
		}

		m_currentRow[ columnIndex ] = label;
		
		(iter == 0) ? m_resultPair._pixel.first = static_cast<uint8_t>(label)
					: m_resultPair._pixel.second = static_cast<uint8_t>(label);

		if ( ++columnIndex >= m_numOfColumns )
		{
			columnIndex = 0;
			std::swap(m_previousRow, m_currentRow);
			std::fill(m_currentRow.begin(), m_currentRow.end(), 0);
		}
	}
	
	return m_resultPair;
}



uint16_t LabelBlock::getNewLabel()
{
	std::lock_guard<std::mutex> lock(m_mutex);

	if ( !m_availableRecycledLabels.empty() ) 
	{
		uint16_t recycledLabel{ m_availableRecycledLabels.back() };

		m_availableRecycledLabels.pop_back();
		return recycledLabel;
	}

	return m_nextLabel++;
}




void LabelBlock::getRecycledLabels()
{
	thread_local uint16_t recycledLabel{ 0 };

	while ( m_isRunning )
	{
		auto recycledLabelPtr = m_recycleLabelQueue->popMessage();

		if ( !recycledLabelPtr || !*recycledLabelPtr )
			continue;

		m_availableRecycledLabels.emplace_back( *recycledLabelPtr );
	}
}




void LabelBlock::run()
{
	int columnIndex{ 0 };
	thread_local PixelPair pixelPair;

	while ( m_isRunning )
	{
		auto startTime = std::chrono::high_resolution_clock::now();


		auto messagePtr = m_inputQueue->popMessage();
		if (!messagePtr)
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(5));
			continue;
		}

		pixelPair = *messagePtr;
		
		pixelPair = std::move( processLabels(pixelPair, columnIndex) );

		m_outputQueue->pushMessage( std::move(pixelPair) );

		auto processingTime = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::high_resolution_clock::now() - startTime);

		if (processingTime.count() < m_processTime)
		{
			std::this_thread::sleep_for(std::chrono::nanoseconds(m_processTime - processingTime.count()));
		}
	}
}




void LabelBlock::setInputQueue(std::shared_ptr<MessageQueue<PixelPair>> inQueue)
{
	m_inputQueue = inQueue;
}



void LabelBlock::setOutputQueue(std::shared_ptr<MessageQueue<PixelPair>> outQueue)
{
	m_outputQueue = outQueue;
}




#include "../lib/CSVTest.hpp"



CSVTest::CSVTest(std::string fileName, uint8_t numberOfColumns) :
	m_counterRow(0),
	m_counterColumn(0),
	m_numberOfColumns(numberOfColumns),
	m_currentRow(),
	m_fileName(fileName),
	m_line(""),
	m_fileStream(fileName),
	m_pixelPair()
{
	if ( !m_fileStream.is_open() )
	{
		m_fileStream.open(m_fileName, std::ios::in);
		if ( m_fileStream.peek() == std::ifstream::traits_type::eof() )
		{
			throw std::runtime_error("CSV file is empty");
		}
		
		if ( !m_fileStream.is_open() )
		{
			throw std::runtime_error("Failed to open CSV file");
		}
	}

	// Figure out the delimiter being used in the CSV file
	std::string firstLine;
	
	std::getline(m_fileStream, firstLine);
	
	if ( firstLine.find(',') != std::string::npos )
	{
		m_delimiter = ',';
	}
	else
	{
		m_delimiter = ' ';
	}

	std::cout << "CSV file opened successfully with delimiter: '" << m_delimiter << "'\n";

	// Reset the file stream to the beginning after reading the first line
	m_fileStream.clear();
	m_fileStream.seekg(0, std::ios::beg);
	
}



CSVTest::~CSVTest()
{
	if ( m_fileStream.is_open() )
	{
		m_fileStream.close();
	}
}



PixelPair CSVTest::readTwoPixelsFromCSV()
{
	if ( m_currentRow.empty() || m_counterColumn + 1 >= m_currentRow.size() ) 
	{
		if ( !std::getline( m_fileStream, m_line ) )
		{
			throw std::out_of_range("End of CSV file reached or no more data available");
		}
		m_currentRow.clear();
		
		std::stringstream ss(m_line);
		std::string pixelValue;
		
		while ( std::getline(ss, pixelValue, m_delimiter) )
			m_currentRow.push_back(static_cast<uint8_t>(std::stoi(pixelValue)));
		
		m_counterColumn = 0;
	}

	m_pixelPair._pixel = { m_currentRow[m_counterColumn++], m_currentRow[m_counterColumn++] };

	return m_pixelPair;
}

#pragma once

#include <iostream>
#include <sstream>
#include <fstream>
#include <vector>

#include "../lib/PixelPair.hpp"


/**
* @brief
* This class is used to read pixel pairs from a CSV file for testing.
* The CSV file should contain pixel values in pairs, separated by spaces.
*/
class CSVTest
{
private:
	int m_counterRow;
	int m_counterColumn;
	int m_numberOfColumns;
	char m_delimiter;

	std::string m_fileName;
	std::string m_line;
	std::fstream m_fileStream;

	std::vector<uint8_t> m_currentRow;

	PixelPair m_pixelPair;

public:
	/**
	* @brief Constructor for CSVTest. Opens the specified CSV file and initializes a file stream.
	*/
	CSVTest(std::string, uint8_t);

	/**
	* @brief Destructor for CSVTest. Closes the file stream if it is open.
	*/
	~CSVTest();


	/**
	* @brief Reads two pixel values from the CSV file at a time. Keeps track of the current row and column.
	* @return A PixelPair containing two pixel values read from the CSV file.
	*/
	PixelPair readTwoPixelsFromCSV();

};
#pragma once


#include <string>
#include <utility>


/**
* @brief
* A simple struct that holds two pixels of type uint8_t (0 - 255) and a string for metadata.
* Cache aligned to 16 bytes, which fits nicely on modern CPU cache lines.
* Also opens up possibility for SIMD operations if required.
*/
struct alignas(16) PixelPair
{  
	std::pair<uint8_t, uint8_t> _pixel;
	std::pair<uint8_t, uint8_t> _mergedFrom;
	char _metadata[12];

	/**
	 * Default constructor initializes the pixel pair to (0, 0) and metadata to an empty string.
	 * @param None
	 */
	constexpr PixelPair() noexcept : 
		_pixel( 0, 0 ),
		_mergedFrom( 0, 0 ),
		_metadata{}
	{
	}


	/**
	 * Constructor initializes the pixel pair and sets mergedFrom to (0, 0) with empty metadata.
	 * @param pixel A pair of uint8_t representing two pixels.
	 */
	PixelPair(const std::pair<uint8_t, uint8_t>& pixel) :
		_pixel(pixel),
		_mergedFrom( 0, 0 ),
		_metadata{}
	{
	}


	/**
	 * Constructor initializes both pixel pairs with empty metadata.
	 * @param pixel A pair of uint8_t representing the two pixels.
	 * @param mergedFrom A pair of uint8_t representing the source pixels this was merged from.
	 */
	PixelPair(const std::pair<uint8_t, uint8_t>& pixel, const std::pair<uint8_t, uint8_t>& mergedFrom) :
		_pixel(pixel),
		_mergedFrom(mergedFrom),
		_metadata{}
	{
	}


	/**
	 * Constructor that initializes the pixel pair with given pixel values and metadata.
	 * @param pixel A pair of uint8_t representing the two pixels.
	 * @param metadata A string containing metadata associated with the pixel pair.
	 */
	PixelPair(const std::pair<uint8_t, uint8_t>& pixel, const std::string& metadata) :
		_pixel(pixel),
		_mergedFrom(0, 0),
		_metadata{}
	{
		const size_t copySize = std::min(metadata.size(), size_t(11));
		std::memcpy(_metadata, metadata.c_str(), copySize);
		_metadata[copySize] = '\0';
	}


	/**
	 * Constructor that initializes the pixel pair with given pixel values and metadata.
	 * @param pixel A pair of uint8_t representing the two pixels.
	 * @param pixel A pair of uint8_t representing the merged labels.
	 * @param metadata A string containing metadata associated with the pixel pair.
	 */
	PixelPair(const std::pair<uint8_t, uint8_t>& pixel, const std::pair<uint8_t, uint8_t>& label, const std::string& metadata) :
		_pixel(pixel),
		_mergedFrom(label),
		_metadata{}
	{
		const size_t copySize = std::min(metadata.size(), size_t(11));
		std::memcpy(_metadata, metadata.c_str(), copySize);
		_metadata[copySize] = '\0';
	}
};

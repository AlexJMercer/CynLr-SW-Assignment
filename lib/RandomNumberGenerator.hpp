#pragma once

#include <random>
#include <optional>

#include "../lib/PixelPair.hpp"


/**
* @brief This class is used to generate random pixel pairs.
* 
* @details
* It uses a random number generator to create pairs of pixel values.
*/
class RandomNumberGenerator
{
private:
	int m_minValue;
	int m_maxValue;
	int m_seedValue;

	std::random_device m_randomDevice;
	std::mt19937 m_randomGenerator;
	std::uniform_int_distribution<short> m_uniformDistribution;

	/**
	* @brief Generates a random number.
	*/
	inline uint8_t generateRandom();


public:
	/**
	* @brief Default constructor for RandomNumberGenerator. Initializes the random number generator and distribution.
	* @param minValue Minimum value for the random number generation (default is 0).
	* @param maxValue Maximum value for the random number generation (default is 255).
	* @param seedValue Optional seed value for the random number generator (default is std::nullopt).
	*/
	RandomNumberGenerator(int min = 0, int max = 255, std::optional<int> seed = std::nullopt);
	~RandomNumberGenerator() = default;

	/**
	* @brief Generates two random values between 0 and 255.
	* @return A PixelPair containing two random pixel values.
	*/
	PixelPair getRandomNumberPair();
};
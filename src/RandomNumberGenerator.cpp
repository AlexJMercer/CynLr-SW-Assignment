
#include "../lib/RandomNumberGenerator.hpp"



RandomNumberGenerator::RandomNumberGenerator(int min, int max, std::optional<int> seed) :
	m_minValue(min),
	m_maxValue(max),
	m_seedValue(seed.value_or(m_randomDevice())),
	m_randomGenerator(m_seedValue),
	m_uniformDistribution(m_minValue, m_maxValue)
{
}

inline uint8_t RandomNumberGenerator::generateRandom()
{
	return static_cast<uint8_t>( m_uniformDistribution(m_randomGenerator) );
}

PixelPair RandomNumberGenerator::getRandomNumberPair()
{
	return PixelPair({ generateRandom(), generateRandom() });
}
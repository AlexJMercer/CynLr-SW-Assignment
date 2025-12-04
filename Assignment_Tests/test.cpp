#include "pch.h"


#include "../src/DataGenerationBlock.cpp"
#include "../src/TraceComputeBlock.cpp"
#include "../src/LabelBlock.cpp"
#include "../src/CSVTest.cpp"
#include "../src/RandomNumberGenerator.cpp"
#include "../src/FilterThreshold.cpp"
#include "../src/Pipeline.cpp"



TEST(DefaultTest, Default) 
{
  EXPECT_EQ(1, 1);
  EXPECT_TRUE(true);
}






TEST(CSVTest, ReadTwoPixelsFromCSV) 
{
 
    // Test reading the first line
    CSVTest csvTest("E://CynLr_Assignment/data/test.csv", 10);
    
    PixelPair pair1 = csvTest.readTwoPixelsFromCSV();
    
    EXPECT_EQ(pair1._pixel.first, 145);
    EXPECT_EQ(pair1._pixel.second, 92);

    pair1 = csvTest.readTwoPixelsFromCSV();
    EXPECT_EQ(pair1._pixel.first, 137);
    EXPECT_EQ(pair1._pixel.second, 222);
    
    pair1 = csvTest.readTwoPixelsFromCSV();
    EXPECT_EQ(pair1._pixel.first, 232);
    EXPECT_EQ(pair1._pixel.second, 156);
    
    pair1 = csvTest.readTwoPixelsFromCSV();
    EXPECT_EQ(pair1._pixel.first, 250);
    EXPECT_EQ(pair1._pixel.second, 139);
    
    pair1 = csvTest.readTwoPixelsFromCSV();
    EXPECT_EQ(pair1._pixel.first, 140);
    EXPECT_EQ(pair1._pixel.second, 222);
    
	// This is in the second line
    pair1 = csvTest.readTwoPixelsFromCSV();
    EXPECT_EQ(pair1._pixel.first, 8);
    EXPECT_EQ(pair1._pixel.second, 112);

}



TEST(RandomNumberGenerator, getRandomNumberPair) 
{
    RandomNumberGenerator rng;
    
    PixelPair pair1 = rng.getRandomNumberPair();
    EXPECT_GE(pair1._pixel.first, 0);
    EXPECT_LE(pair1._pixel.first, 255);
    EXPECT_GE(pair1._pixel.second, 0);
    EXPECT_LE(pair1._pixel.second, 255);
    
    PixelPair pair2 = rng.getRandomNumberPair();
    EXPECT_GE(pair2._pixel.first, 0);
    EXPECT_LE(pair2._pixel.first, 255);
    EXPECT_GE(pair2._pixel.second, 0);
    EXPECT_LE(pair2._pixel.second, 255);
}





TEST(FilterThreshold, InputOutputRatio)
{
    const int numColumns = 12;
    const int thresholdVal = 90;
    const int processTime = 100;
    
    // Create filter with message queues
    auto inputQueue = std::make_shared<MessageQueue<PixelPair>>();
    auto outputQueue = std::make_shared<MessageQueue<PixelPair>>();
    
    FilterThreshold filter(numColumns, thresholdVal, processTime);
    filter.setInputQueue(inputQueue);
    filter.setOutputQueue(outputQueue);
    
    
    const int inputCount = 66;
    
    for (int i = 0; i < inputCount; ++i) {
        PixelPair pixelPair(std::make_pair(100 + i, 150 + i));
        inputQueue->pushMessage(std::move(pixelPair));
    }
    
 
    filter.run();

    inputQueue->stop();
    
	std::this_thread::sleep_for(std::chrono::milliseconds(50));

    filter.stop();


    int outputCount = 0;
    try {
        while ( !outputQueue->isEmpty() ) {
            auto result = outputQueue->popMessage(); // This should timeout/throw when empty
            outputCount++;
            std::cout << "Output " << outputCount << ": (" 
                      << static_cast<int>(result->_pixel.first) << ", "
                      << static_cast<int>(result->_pixel.second) << ")" << std::endl;
            
        }
    } catch (...) {
        // Expected when queue is empty
    }
    
    std::cout << "Input PixelPairs: " << inputCount << std::endl;
    std::cout << "Output PixelPairs: " << outputCount << std::endl;
    std::cout << "Amplification factor: " << (outputCount / static_cast<double>(inputCount)) << std::endl;
    
    // The output should be 5x the input (for numColumns=10, we get 5 pairs per row)
    EXPECT_EQ(outputCount, inputCount);
}






TEST(MessageQueue, PushPop)
{
    MessageQueue<PixelPair> queue;

    // Push 3 messages
    queue.pushMessage(PixelPair(std::make_pair(10, 20)));
    queue.pushMessage(PixelPair(std::make_pair(30, 40)));
    queue.pushMessage(PixelPair(std::make_pair(50, 60)));
    queue.pushMessage(PixelPair(
        std::make_pair(static_cast<uint8_t>(0), static_cast<uint8_t>(0)),
        std::make_pair(static_cast<uint8_t>(2), static_cast<uint8_t>(3)),
        "MERGE"));

    // Check size
    EXPECT_EQ(queue.size(), 4);
    EXPECT_FALSE(queue.isEmpty());

    // Pop and check in FIFO order
    PixelPair result1 = *queue.popMessage();
    EXPECT_EQ(result1._pixel.first, 10);
    EXPECT_EQ(result1._pixel.second, 20);
    EXPECT_EQ(queue.size(), 3);

    PixelPair result2 = *queue.popMessage();
    EXPECT_EQ(result2._pixel.first, 30);
    EXPECT_EQ(result2._pixel.second, 40);
    EXPECT_EQ(queue.size(), 2);

    PixelPair result3 = *queue.popMessage();
    EXPECT_EQ(result3._pixel.first, 50);
    EXPECT_EQ(result3._pixel.second, 60);
    EXPECT_EQ(queue.size(), 1);

	PixelPair result4 = *queue.popMessage();
	EXPECT_EQ(result4._pixel.first, 0);
	EXPECT_EQ(result4._pixel.second, 0);
	EXPECT_EQ(result4._mergedFrom.first, 2);
	EXPECT_EQ(result4._mergedFrom.second, 3);
	EXPECT_EQ(std::strncmp("MERGE", result4._metadata, 5), 0);

	std::cout << "Metadata: " << result4._metadata << "!" << std::endl;
    
    // Check if queue is empty after all pops
    EXPECT_TRUE(queue.isEmpty());
    EXPECT_EQ(queue.size(), 0);

    // Check push pop with uint16_t
	MessageQueue<uint16_t> uint16Queue;

    uint16Queue.pushMessage(100);
    uint16Queue.pushMessage(200);
    uint16Queue.pushMessage(300);
    EXPECT_EQ(uint16Queue.size(), 3);
    EXPECT_FALSE(uint16Queue.isEmpty());
    auto msg1 = *uint16Queue.popMessage();
    EXPECT_EQ(msg1, 100);
    EXPECT_EQ(uint16Queue.size(), 2);
    auto msg2 = *uint16Queue.popMessage();
    EXPECT_EQ(msg2, 200);
    EXPECT_EQ(uint16Queue.size(), 1);
    auto msg3 = *uint16Queue.popMessage();
    EXPECT_EQ(msg3, 300);
	EXPECT_EQ(uint16Queue.size(), 0);
}
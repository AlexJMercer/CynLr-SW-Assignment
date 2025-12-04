#include <crtdbg.h> // For _CrtSetDbgFlag and related macros
#include <conio.h>

#include "../lib/Pipeline.hpp"



static void printUsage()
{
	std::cout << "Usage: CynLr_Assignment.exe [options]\n";
	std::cout << "Options:\n";
	std::cout << "  -h, --help		Show help message and exit\n";
	std::cout << "  -t, --test		Run in test mode\n";
	std::cout << "  -m  <mode>		Specify the mode of operation\n";
	std::cout << "  -T  <value>		Specify the time interval 'T' in microseconds\n";
	std::cout << "  -Tv <value>		Specify the Threshold Value\n";
	std::cout << "\n";
}




std::vector<int> parseCommandLineArguments(int argc, char **argv)
{
	int numOfColumns{ 20 }, processTime{ 50 }, thresholdValue{ 100 }, testMode{ 0 };

	// Default values when flags are not set
	if ( argc >= 2 )
	{
		// Parse command line arguments
		for (int i{ 1 }; i < argc; ++i)
		{
			if (strcmp(argv[ i ], "--help") == 0 || strcmp(argv[ i ], "-h") == 0)
			{
				printUsage();
				exit(0);
			}
			else if (strcmp(argv[ i ], "--test") == 0 || strcmp(argv[ i ], "-t") == 0)
			{
				std::cout << "Running in test mode." << std::endl;

				numOfColumns = 10;
				processTime = 1000;
				thresholdValue = 100;
				testMode = 1;
			}
			else if (strcmp(argv[ i ], "-m") == 0 && i + 1 < argc)
			{
				numOfColumns = atoi(argv[ ++i ]);
				std::cout << "Number of Columns: " << numOfColumns << std::endl;
			}
			else if (strcmp(argv[ i ], "-T") == 0 && i + 1 < argc)
			{
				processTime = atoi(argv[ ++i ]);
				std::cout << "Process Time (T in nanoseconds): " << processTime << std::endl;
			}
			else if (strcmp(argv[ i ], "-Tv") == 0 && i + 1 < argc)
			{
				thresholdValue = atoi(argv[ ++i ]);
				std::cout << "Threshold Value (Tv): " << thresholdValue << std::endl;
			}
			else
			{
				std::cerr << "Unknown option: " << argv[ i ] << std::endl;
				printUsage();
				exit(1);
			}
		}
	}


	return { numOfColumns, processTime, thresholdValue, testMode };
}




int main(int argc, char **argv)  
{  
	std::cout.sync_with_stdio(false);

    auto parsedArguments	= parseCommandLineArguments(argc, argv);
    int numOfColumns		= parsedArguments[0];  
    int processTime			= parsedArguments[1];
    int thresholdValue		= parsedArguments[2];
    int testMode			= parsedArguments[3];

    // Begin main logic of program
	PipelineHandler pipeline(numOfColumns, processTime, thresholdValue, testMode);

	pipeline.startPipeline();

	std::cout << "Press Enter to STOP\n";
	
	// Wait for user to press Enter OR if stop request is set globally
	while (!pipeline.getGlobalStopRequest())
	{
		// Check if input is available
		/*if (_kbhit())
		{
			(void)_getch();
			break;
		}
		*/
		
		if (std::cin.peek() != EOF)
		{
			std::cin.get();
			break;
		}

		std::this_thread::sleep_for(std::chrono::milliseconds(100));
	}



	std::cout << "\n\nExiting...";

	pipeline.stopPipeline();


	return 0;
}

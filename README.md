### **Introduction**



This assignment was given to me, Tathagata, as part of the interview process for CynLr. This is an application that essentially emulates a line scan camera and processes data in different stages of a pipeline.



### **Prerequisites**



All code has been written in Visual Studio 2022, with no use of external libraries. C++17 has been used for this application. Header files are present in ./lib, while all source files are in ./src



For the Design Overview document, it is present in the root directory.



Moreover, 3 example test CSV files have been provided, along with the Python script used to generate the files. This will allow you to further generate bigger CSV files for testing, if required.





## **How to Build**



**Build Instructions:**


General

* Configuration Type: .exe
* Windows SDK Version: 10.0
* Platform Toolset: Visual Studio 2022 (v143)
* C++ Standard: ISO C++17
* C Standard: Legacy MSVC
  

Debugging:

* command arguments: --test		(If you want to test from CSV within IDE in DEBUG mode)



**NOTE:** 

NO Additional Include Directories 

Precompiled Headers NOT used.





**NOTE:** The executables have been removed from this package due to breaking Google Drive's ToS. Fingers crossed the solution will build.



* The entrypoint for the application is CynLr\_Assignment.cpp
* The build order must be CynLr\_Assignment -> Assignment\_Tests







### **Run the App**



While running the application from within Visual Studio, a few default arguments are provided.



If you need to run the application from the terminal, here are a few flags that can be provided:

* -m 	: Number of Columns
* -T 	: Time Interval
* -Tv 	: Initial Threshold Value
* -t / --test : To enable test mode (Uses CSVTest instead of Random Number Generation)
* -h	: Displays help in terminal, same as here.







If there are any issues, please let me know. Thank you!


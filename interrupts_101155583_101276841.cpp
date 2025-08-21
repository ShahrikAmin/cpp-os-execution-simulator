#include <iostream>
#include <fstream>
#include <string>
#include <iomanip>	 // For std::hex and std::setw
#include <algorithm> // For std::remove
#include <cstdlib>	 // For rand() and srand()
#include <stdexcept> // For std::invalid_argument and std::out_of_range
#include <vector>
#include <ctime> // For time()

int runningTime = 0;
int nextPID = 12;

int vectorTable[] = {
	0x01E3, 0x029C, 0x0695, 0x042B, 0x0292, 0x048B,
	0x0639, 0x00BD, 0x06EF, 0x036C, 0x07B0, 0x01F8,
	0x03B9, 0x06C7, 0x0165, 0x0584, 0x02DF, 0x05B3,
	0x060A, 0x0765, 0x07B7, 0x0523, 0x03B7, 0x028C,
	0x05E8, 0x05D3};

struct MemoryPartition
{
	unsigned int partitionNumber;
	unsigned int size;
	std::string code;
};

struct PCB
{
	int pid;
	std::string programName;
	unsigned int partitionNumber;
	unsigned int size;
	unsigned int remainingCPUTime;
};

struct ExternalFile
{
	std::string programName;
	unsigned int size;
};

std::vector<MemoryPartition> memoryPartitions = {
	{1, 40, "free"},
	{2, 25, "free"},
	{3, 15, "free"},
	{4, 10, "free"},
	{5, 8, "free"},
	{6, 1, "init"}};

std::vector<PCB> pcbTable;
std::vector<ExternalFile> externalFiles;

// Function prototypes
void loadExternalFiles(const std::string &filename);
void saveSystemStatus(int time, const std::string &filename, bool append);
void readTraceFile(const std::string &filename, std::ofstream &outFile, int &currentPID);
int simulateFork(std::ifstream &file, std::ofstream &outFile, int currentPID);
void simulateExec(std::ifstream &file, std::ofstream &outFile, int &currentPID);
void executeStandardInterruptProcedure(std::ifstream &file, bool isSyscall, std::ofstream &outFile);

void loadExternalFiles(const std::string &filename)
{
	std::ifstream file(filename);

	// Check if the file was opened successfully
	if (!file.is_open())
	{
		std::cerr << "Failed to open file: " << filename << std::endl;
		return;
	}

	std::string programName;
	unsigned int size;

	while (file >> programName >> size)
	{
		programName.erase(std::remove(programName.begin(), programName.end(), ','), programName.end());
		externalFiles.push_back({programName, size});
	}
}

void saveSystemStatus(int time, const std::string &filename, bool append)
{
	std::ofstream sysFile;
	if (append)
	{
		sysFile.open(filename, std::ios_base::app);
	}
	else
	{
		sysFile.open(filename);
	}
	if (!sysFile.is_open())
	{
		throw std::runtime_error("Error: Could not open system status file.");
	}

	if (append)
	{
		sysFile << "!-----------------------------------------------------------!" << std::endl;
		sysFile << "!-----------------------------------------------------------!" << std::endl;
		sysFile << "!-----------------------------------------------------------!" << std::endl;
	}
	else
	{
		sysFile << "!-----------------------------------------------------------!" << std::endl;
	}

	sysFile << "Save Time: " << time << " ms" << std::endl;
	sysFile << "+--------------------------------------------+" << std::endl;
	sysFile << "| PID |Program Name |Partition Number | size |" << std::endl;
	sysFile << "+--------------------------------------------+" << std::endl;

	for (const auto &pcb : pcbTable)
	{
		sysFile << "| " << std::setw(3) << pcb.pid << " | " << std::setw(12) << pcb.programName << " | " << std::setw(15)
				<< pcb.partitionNumber << " | " << std::setw(4) << pcb.size << " |" << std::endl;
	}

	sysFile << "+--------------------------------------------+" << std::endl;
	sysFile << "!-----------------------------------------------------------!" << std::endl;
}

void readTraceFile(const std::string &filename, std::ofstream &outFile, int &currentPID)
{
	std::ifstream file;
	file.open(filename);

	// Error checking for file opening
	if (!file.is_open())
	{
		throw std::runtime_error("Error: Could not open input file.");
	}

	std::string mystring;
	int forkCount = 0;

	while (file >> mystring)
	{
		if (mystring == "CPU,")
		{
			// Process CPU time
			if (!(file >> mystring))
			{
				throw std::runtime_error("Error: Unexpected end of file while reading CPU time.");
			}

			try
			{
				int cpuTime = std::stoi(mystring);
				outFile << std::to_string(runningTime) + ", " + mystring + ", CPU execution" << std::endl;
				runningTime += cpuTime;
			}
			catch (const std::invalid_argument &)
			{
				throw std::runtime_error("Error: Invalid CPU time format.");
			}
			catch (const std::out_of_range &)
			{
				throw std::runtime_error("Error: CPU time out of range.");
			}
		}
		else if (mystring == "SYSCALL")
		{
			executeStandardInterruptProcedure(file, true, outFile);
		}
		else if (mystring == "END_IO")
		{
			outFile << std::to_string(runningTime) + ", " + "1" + ", check priority of interrupt" << std::endl;
			runningTime += 1;
			outFile << std::to_string(runningTime) + ", " + "1" + ", check if masked" << std::endl;
			runningTime += 1;
			executeStandardInterruptProcedure(file, false, outFile);
		}
		else if (mystring == "FORK,")
		{
			int childPID = simulateFork(file, outFile, currentPID);
			forkCount++;
			// After each fork, the child process continues execution
			currentPID = childPID;
		}
		else if (mystring == "EXEC")
		{
			simulateExec(file, outFile, currentPID);
		}
		else
		{
			throw std::runtime_error("Error: Unrecognized event in the trace file.");
		}
	}
}

int simulateFork(std::ifstream &file, std::ofstream &outFile, int currentPID)
{
	std::string mystring;

	outFile << std::to_string(runningTime) + ", " + "1" + ", switch to kernel mode" << std::endl;
	runningTime += 1;

	int contextSaved = (std::rand() % 3) + 1;
	outFile << std::to_string(runningTime) + ", " + std::to_string(contextSaved) + ", context saved" << std::endl;
	runningTime += contextSaved;

	if (!(file >> mystring))
	{
		throw std::runtime_error("Error: Unexpected end of file while reading fork time.");
	}

	int vectorNumber = 2;
	outFile << std::to_string(runningTime) + ", " + "1" + ", find vector " + "2" + " in memory position 0x"
			<< std::setw(4) << std::setfill('0') << std::hex << 0x0000 + vectorNumber + vectorNumber << std::endl;
	runningTime += 1;
	outFile << std::dec;

	outFile << std::to_string(runningTime) + ", " + "1" + ", load address 0X"
			<< std::setw(4) << std::setfill('0') << std::hex << vectorTable[vectorNumber] << " into the PC"
			<< std::endl;
	runningTime += 1;
	outFile << std::dec;

	int random_number = (std::rand() % std::stoi(mystring)) + 1;

	outFile << std::to_string(runningTime) + ", " + std::to_string(random_number) + ", FORK: copy parent PCB to child PCB" << std::endl;
	runningTime += random_number;

	// Create new PCB for the child process
	int childPID = nextPID++; // Use nextPID, increment after use
	// Find parent PCB
	PCB parentPCB;
	bool parentFound = false;
	for (const auto &pcb : pcbTable)
	{
		if (pcb.pid == currentPID)
		{
			parentPCB = pcb;
			parentFound = true;
			break;
		}
	}
	if (!parentFound)
	{
		throw std::runtime_error("Error: Parent PCB not found.");
	}
	PCB childPCB = parentPCB;
	childPCB.pid = childPID;
	pcbTable.push_back(childPCB);

	outFile << std::to_string(runningTime) + ", " + "0" + ", Child process created with PID " + std::to_string(childPID) << std::endl;

	int schedulerTime = std::stoi(mystring) - random_number;
	outFile << std::to_string(runningTime) + ", " + std::to_string(schedulerTime) + ", scheduler called" << std::endl;
	runningTime += schedulerTime;

	outFile << std::to_string(runningTime) + ", " + "1" + ", IRET" << std::endl;
	runningTime += 1;

	// After fork, output the process table
	saveSystemStatus(runningTime, "system_status_101155583_101276841.txt", true); // append to the file

	// Return childPID so that currentPID can be updated if needed
	return childPID;
}

void simulateExec(std::ifstream &file, std::ofstream &outFile, int &currentPID)
{
	std::string programName, mystring;

	outFile << std::to_string(runningTime) + ", " + "1" + ", switch to kernel mode" << std::endl;
	runningTime += 1;

	int contextSaved = 3;
	outFile << std::to_string(runningTime) + ", " + std::to_string(contextSaved) + ", context saved" << std::endl;
	runningTime += contextSaved;

	// Read the program name
	if (!(file >> programName))
	{
		throw std::runtime_error("Error: Unexpected end of file while reading program name.");
	}
	// remove comma
	programName.erase(std::remove(programName.begin(), programName.end(), ','), programName.end());

	// Read total duration
	if (!(file >> mystring))
	{
		throw std::runtime_error("Error: Unexpected end of file while reading total duration.");
	}
	int totalDuration = std::stoi(mystring);

	// Continue with loading address in vector 3
	int vectorNumber = 3;
	outFile << std::to_string(runningTime) + ", " + "1" + ", find vector " + std::to_string(vectorNumber) + " in memory position 0x" << std::setw(4) << std::setfill('0') << std::hex
			<< (0x0000 + vectorNumber + vectorNumber) << std::endl;
	runningTime += 1;
	outFile << std::dec;

	outFile << std::to_string(runningTime) + ", " + "1" + ", load address 0X" << std::setw(4) << std::setfill('0')
			<< std::hex << vectorTable[vectorNumber] << " into the PC" << std::endl;
	runningTime += 1;
	outFile << std::dec;

	int remainingDuration = totalDuration;
	int execLoadDuration = remainingDuration * 12 / 60;
	int partitionSearchDuration = remainingDuration * 22 / 60;
	int partitionMarkDuration = remainingDuration * 6 / 60;
	int updatePCBTime = remainingDuration * 17 / 60;
	int schedulerDuration = remainingDuration - (execLoadDuration + partitionSearchDuration + partitionMarkDuration + updatePCBTime);

	// Find the program in external files and get its size
	unsigned int programSize = 0;
	bool programFound = false;
	for (const auto &extFile : externalFiles)
	{
		if (extFile.programName == programName)
		{
			programSize = extFile.size;
			programFound = true;
			break;
		}
	}

	if (!programFound)
	{
		outFile << std::to_string(runningTime) + ", " + "1" + ", EXEC failed: program not found" << std::endl;
		return;
	}

	// EXEC: load program
	outFile << std::to_string(runningTime) + ", " + std::to_string(execLoadDuration) + ", EXEC: load " + programName + " of size " + std::to_string(programSize) + "Mb" << std::endl;
	runningTime += execLoadDuration;

	// Best fit memory partition search
	int bestPartitionIndex = -1;
	for (size_t i = 0; i < memoryPartitions.size(); ++i)
	{
		if (memoryPartitions[i].code == "free" && memoryPartitions[i].size >= programSize)
		{
			if (bestPartitionIndex == -1 || memoryPartitions[i].size < memoryPartitions[bestPartitionIndex].size)
			{
				bestPartitionIndex = i;
			}
		}
	}

	if (bestPartitionIndex == -1)
	{
		outFile << std::to_string(runningTime) + ", " + "1" + ", EXEC failed: no suitable partition found" << std::endl;
		return;
	}

	// Mark the old partition as free if not init
	for (auto &partition : memoryPartitions)
	{
		if (partition.partitionNumber == pcbTable[currentPID - 11].partitionNumber && partition.code != "init")
		{
			partition.code = "free";
			break;
		}
	}

	// Found partition
	outFile << std::to_string(runningTime) + ", " + std::to_string(partitionSearchDuration) + ", found partition "
			<< memoryPartitions[bestPartitionIndex].partitionNumber << " with "
			<< memoryPartitions[bestPartitionIndex].size << "Mb of space" << std::endl;
	runningTime += partitionSearchDuration;

	// Mark the partition as occupied
	memoryPartitions[bestPartitionIndex].code = programName;
	outFile << std::to_string(runningTime) + ", " + std::to_string(partitionMarkDuration) + ", partition "
			<< memoryPartitions[bestPartitionIndex].partitionNumber << " marked as occupied" << std::endl;
	runningTime += partitionMarkDuration;

	// Update the PCB of the current process
	bool pcbFound = false;
	for (auto &pcb : pcbTable)
	{
		if (pcb.pid == currentPID)
		{
			pcb.programName = programName;
			pcb.partitionNumber = memoryPartitions[bestPartitionIndex].partitionNumber;
			pcb.size = programSize;
			pcbFound = true;
			break;
		}
	}
	if (!pcbFound)
	{
		throw std::runtime_error("Error: PCB not found for current process.");
	}

	outFile << std::to_string(runningTime) + ", " + std::to_string(updatePCBTime) + ", updating PCB with new information" << std::endl;
	runningTime += updatePCBTime;

	// Scheduler called
	outFile << std::to_string(runningTime) + ", " + std::to_string(schedulerDuration) + ", scheduler called" << std::endl;
	runningTime += schedulerDuration;

	outFile << std::to_string(runningTime) + ", " + "1" + ", IRET" << std::endl;
	runningTime += 1;

	// After exec, output the process table
	saveSystemStatus(runningTime, "system_status_101155583_101276841.txt", true); // append to the file

	// Read the program's trace file
	readTraceFile(programName + ".txt", outFile, currentPID);
}

void executeStandardInterruptProcedure(std::ifstream &file, bool isSyscall, std::ofstream &outFile)
{
	std::string mystring;

	outFile << std::to_string(runningTime) + ", " + "1" + ", switch to kernel mode" << std::endl;
	runningTime += 1;

	int contextSaved = (std::rand() % 3) + 1;
	outFile << std::to_string(runningTime) + ", " + std::to_string(contextSaved) + ", context saved" << std::endl;
	runningTime += contextSaved;

	if (!(file >> mystring))
	{
		throw std::runtime_error("Error: Unexpected end of file while reading vector number.");
	}

	// Remove commas from the string
	mystring.erase(std::remove(mystring.begin(), mystring.end(), ','), mystring.end());

	int vectorNumber;
	try
	{
		vectorNumber = std::stoi(mystring);
	}
	catch (const std::invalid_argument &)
	{
		throw std::runtime_error("Error: Invalid vector number format.");
	}
	catch (const std::out_of_range &)
	{
		throw std::runtime_error("Error: Vector number out of range.");
	}

	// Check bounds for vector as error handling
	if (vectorNumber < 0 || vectorNumber >= static_cast<int>(sizeof(vectorTable) / sizeof(vectorTable[0])))
	{
		throw std::out_of_range("Error: Vector number is out of bounds.");
	}

	outFile << std::to_string(runningTime) + ", " + "1" + ", find vector " + mystring + " in memory position 0x"
			<< std::setw(4) << std::setfill('0') << std::hex << 0x0000 + vectorNumber + vectorNumber << std::endl;
	runningTime += 1;
	outFile << std::dec;

	outFile << std::to_string(runningTime) + ", " + "1" + ", load address 0X"
			<< std::setw(4) << std::setfill('0') << std::hex << vectorTable[vectorNumber] << " into the PC" << std::endl;
	runningTime += 1;
	outFile << std::dec;

	// Duration handling with error checking
	if (!(file >> mystring))
	{
		throw std::runtime_error("Error: Unexpected end of file while reading duration.");
	}

	int duration;
	try
	{
		duration = std::stoi(mystring);
	}
	catch (const std::invalid_argument &)
	{
		throw std::runtime_error("Error: Invalid duration format.");
	}
	catch (const std::out_of_range &)
	{
		throw std::runtime_error("Error: Duration out of range.");
	}

	if (isSyscall)
	{
		int firstDuration = duration / 3;
		int secondDuration = duration / 2;
		int thirdDuration = duration - (firstDuration + secondDuration);

		outFile << std::to_string(runningTime) + ", " + std::to_string(firstDuration) + ", SYSCALL: run the ISR" << std::endl;
		runningTime += firstDuration;
		outFile << std::to_string(runningTime) + ", " + std::to_string(secondDuration) + ", transfer data" << std::endl;
		runningTime += secondDuration;
		outFile << std::to_string(runningTime) + ", " + std::to_string(thirdDuration) + ", check for errors" << std::endl;
		runningTime += thirdDuration;
	}
	else
	{
		outFile << std::to_string(runningTime) + ", " + std::to_string(duration) + ", END_IO" << std::endl;
		runningTime += duration;
	}

	outFile << std::to_string(runningTime) + ", " + "1" + ", IRET" << std::endl;
	runningTime += 1;
}

int main(int argc, char *argv[])
{
	try
	{
		// Check that the input file is provided for error handling
		if (argc < 2)
		{
			throw std::runtime_error("Usage: program_name input_file");
		}

		std::string inputFile = argv[1];
		std::string outputFile = "execution.txt";

		// Load external files
		loadExternalFiles("external_files_101155583_101276841.txt");

		// Initialize the init process
		PCB initProcess = {11, "init", 6, 1, 0}; // PID 11, size 1
		pcbTable.push_back(initProcess);

		int currentPID = 11; // Set current PID to init process

		// Output the system status at time 0 ms
		saveSystemStatus(0, "system_status_101155583_101276841.txt", false); // overwrite the file

		// Open the output file for execution trace
		std::ofstream outFile(outputFile);
		if (!outFile.is_open())
		{
			throw std::runtime_error("Error: Could not open output file.");
		}

		std::srand(std::time(0));

		readTraceFile(inputFile, outFile, currentPID);
	}
	catch (const std::exception &e)
	{
		std::cerr << e.what() << std::endl;
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}

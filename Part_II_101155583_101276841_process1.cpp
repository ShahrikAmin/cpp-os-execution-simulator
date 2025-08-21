#include <iostream>
#include <unistd.h> // for fork and sleep()
#include <cstdlib>
#include <sys/wait.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h> // For semaphores
#include <ctime>	 // For time()

union semun
{
	int val;
	struct semid_ds *buf;
	unsigned short *array;
};

int main()
{
	srand(time(NULL));

	key_t key = 0606;
	key_t semkey = 1234;
	int shmid, semid;
	int *shared_random;

	// Create shared memory segment
	shmid = shmget(key, sizeof(int), 0666 | IPC_CREAT);
	if (shmid == -1)
	{
		perror("shmget failed");
		exit(1);
	}

	// Attach to shared memory
	shared_random = (int *)shmat(shmid, NULL, 0);
	if (shared_random == (void *)-1)
	{
		perror("shmat failed");
		exit(1);
	}

	*shared_random = -1; // Initialize shared variable

	// Create semaphore
	semid = semget(semkey, 1, 0666 | IPC_CREAT);
	if (semid == -1)
	{
		perror("semget failed");
		exit(1);
	}

	// Initialize semaphore to 1
	union semun sem_attr;
	sem_attr.val = 1;
	if (semctl(semid, 0, SETVAL, sem_attr) == -1)
	{
		perror("semctl SETVAL failed");
		exit(1);
	}

	// Define semaphore operations
	struct sembuf sem_wait = {0, -1, SEM_UNDO};
	struct sembuf sem_signal = {0, 1, SEM_UNDO};

	pid_t pid2 = -1;

	while (1)
	{
		int randomNumber = rand() % 11; // Generates number between 0 and 10

		if (semop(semid, &sem_wait, 1) == -1)
		{
			perror("semop wait failed");
			exit(1);
		}

		// Critical section: Write to shared memory
		*shared_random = randomNumber;
		std::cout << "I am Process 1, random number: " << randomNumber << std::endl;

		if (randomNumber > 5)
		{
			std::cout << "High value" << std::endl;
		}
		else
		{
			std::cout << "Low value" << std::endl;
		}

		if (semop(semid, &sem_signal, 1) == -1)
		{
			perror("semop signal failed");
			exit(1);
		}

		// Start Process 2 if random number is 9
		if (randomNumber == 9 && pid2 == -1)
		{
			pid2 = fork();
			if (pid2 == 0)
			{
				// Child process executes Process 2
				execl("./Part_II_101155583_101276841_process2", "process2", NULL);
				perror("execl failed");
				exit(1);
			}
			else if (pid2 < 0)
			{
				perror("fork failed");
				exit(1);
			}
		}

		// Terminate if random number is 0
		if (randomNumber == 0)
		{
			std::cout << "Random number is 0. Terminating Process 1." << std::endl;
			break;
		}

		sleep(2);
	}

	// Wait for Process 2 to finish, if it's running
	if (pid2 > 0)
	{
		waitpid(pid2, NULL, 0);
	}

	// Detach and remove shared memory
	if (shmdt(shared_random) == -1)
	{
		perror("shmdt failed");
	}
	if (shmctl(shmid, IPC_RMID, NULL) == -1)
	{
		perror("shmctl failed");
	}

	// Remove semaphore
	if (semctl(semid, 0, IPC_RMID) == -1)
	{
		perror("semctl IPC_RMID failed");
	}

	return 0;
}

#include <iostream>
#include <cstdlib>
#include <unistd.h> // for sleep()
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h> // For semaphores

union semun
{
	int val;
	struct semid_ds *buf;
	unsigned short *array;
};

int main()
{
	key_t key = 0606;	 // Same key as in Process 1 for shared memory
	key_t semkey = 1234; // Same key as in Process 1 for semaphore
	int shmid, semid;
	int *shared_random;

	// Attach to existing shared memory segment
	if ((shmid = shmget(key, sizeof(int), 0666)) == -1)
	{
		perror("shmget failed");
		exit(1);
	}

	if ((shared_random = (int *)shmat(shmid, NULL, 0)) == (void *)-1)
	{
		perror("shmat failed");
		exit(1);
	}

	// Get the semaphore created by Process 1
	if ((semid = semget(semkey, 1, 0666)) == -1)
	{
		perror("semget failed");
		exit(1);
	}

	// Define semaphore operations
	struct sembuf sem_wait = {0, -1, SEM_UNDO};
	struct sembuf sem_signal = {0, 1, SEM_UNDO};

	while (1)
	{
		if (semop(semid, &sem_wait, 1) == -1)
		{
			perror("semop wait failed");
			exit(1);
		}

		// Critical section: Read from shared memory
		int randomNumber = *shared_random;
		std::cout << "I am Process 2, random number: " << randomNumber << std::endl;

		if (semop(semid, &sem_signal, 1) == -1)
		{
			perror("semop signal failed");
			exit(1);
		}

		// Terminate if random number is 0
		if (randomNumber == 0)
		{
			std::cout << "Random number is 0, Process 2 exiting" << std::endl;
			break;
		}

		sleep(2);
	}

	// Detach from shared memory
	if (shmdt(shared_random) == -1)
	{
		perror("shmdt failed");
	}

	return 0;
}

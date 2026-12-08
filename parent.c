#include <stdio.h>
#include <windows.h>
#include <string.h>

#define N 4
#define P 4

int main()
{
    int A[N][N] = {
        {1, 2, 3, 4},
        {5, 6, 7, 8},
        {9, 10, 11, 12},
        {13, 14, 15, 16}
    };

    int B[N][N] = {
        {1, 2, 3, 4},
        {5, 6, 7, 8},
        {9, 10, 11, 12},
        {13, 14, 15, 16}
    };

    // Create shared memory
    HANDLE hMap = CreateFileMappingA(
        INVALID_HANDLE_VALUE,
        NULL,
        PAGE_READWRITE,
        0,
        sizeof(int) * 3 * N * N,
        "MatrixSharedMemory"
    );

    if (hMap == NULL)
    {
        printf("Shared memory creation failed.\n");
        return 1;
    }

    int (*data)[N] = MapViewOfFile(
        hMap,
        FILE_MAP_ALL_ACCESS,
        0, 0, 0
    );

    if (data == NULL)
    {
        CloseHandle(hMap);
        return 1;
    }

    int (*sharedA)[N] = data;
    int (*sharedB)[N] = data + N;
    int (*C)[N] = data + 2 * N;

    memcpy(sharedA, A, sizeof(A));
    memcpy(sharedB, B, sizeof(B));
    memset(C, 0, sizeof(int) * N * N);

    PROCESS_INFORMATION pi[P];
    STARTUPINFOA si[P];

    char command[256];

    printf("Parent Process PID: %lu\n",
           GetCurrentProcessId());

    // Create worker processes
    for (int i = 0; i < P; i++)
    {
        ZeroMemory(&si[i], sizeof(si[i]));
        si[i].cb = sizeof(si[i]);

        ZeroMemory(&pi[i], sizeof(pi[i]));

        sprintf(command,
                "worker.exe %d MatrixSharedMemory", i);

        if (!CreateProcessA(
            NULL,
            command,
            NULL,
            NULL,
            FALSE,
            0,
            NULL,
            NULL,
            &si[i],
            &pi[i]))
        {
            printf("Worker creation failed: %lu\n",
                   GetLastError());

            for (int j = 0; j < i; j++)
            {
                TerminateProcess(pi[j].hProcess, 1);
                CloseHandle(pi[j].hThread);
                CloseHandle(pi[j].hProcess);
            }

            UnmapViewOfFile(data);
            CloseHandle(hMap);
            return 1;
        }
    }

    // Wait for all workers
    for (int i = 0; i < P; i++)
    {
        WaitForSingleObject(pi[i].hProcess, INFINITE);

        CloseHandle(pi[i].hProcess);
        CloseHandle(pi[i].hThread);
    }

    // Display result
    printf("\nResult Matrix C = A x B:\n\n");

    for (int i = 0; i < N; i++)
    {
        for (int j = 0; j < N; j++)
        {
            printf("%5d", C[i][j]);
        }

        printf("\n");
    }

    UnmapViewOfFile(data);
    CloseHandle(hMap);

    return 0;
}

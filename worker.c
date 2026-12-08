#include <stdio.h>
#include <windows.h>
#include <stdlib.h>

#define N 4

int main(int argc, char *argv[])
{
    if (argc < 3)
        return 1;

    int row = atoi(argv[1]);

    HANDLE hMap = OpenFileMappingA(
        FILE_MAP_ALL_ACCESS,
        FALSE,
        argv[2]
    );

    if (hMap == NULL)
    {
        printf("Cannot open shared memory.\n");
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

    int (*A)[N] = (int (*)[N])data;
    int (*B)[N] = (int (*)[N])(data + N);
    int (*C)[N] = (int (*)[N])(data + 2 * N);

    printf("Worker %d (PID: %lu) calculating Row %d\n",
           row + 1, GetCurrentProcessId(), row + 1);

    for (int j = 0; j < N; j++)
    {
        C[row][j] = 0;

        for (int k = 0; k < N; k++)
        {
            C[row][j] += A[row][k] * B[k][j];
        }
    }

    UnmapViewOfFile(data);
    CloseHandle(hMap);

    return 0;
}

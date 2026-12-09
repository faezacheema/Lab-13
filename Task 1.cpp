#include <iostream>
#include <cstdlib>   // rand, srand
#include <ctime>     // clock

using namespace std;

struct Student {
    int id;
    int marks;   // may be negative (grace system): -50 .. +150
};

// ---------------------------------------------------------------------
// Stable counting sort on Student::marks (ascending).
// verbose = true prints count[] before and after the prefix-sum step.
// ---------------------------------------------------------------------
void countingSort(Student* arr, int n, bool verbose = false) {
    if (n <= 1) return;                       // edge case: empty / single element

    // Step 1: find the range of keys
    int minVal = arr[0].marks, maxVal = arr[0].marks;
    for (int i = 1; i < n; i++) {
        if (arr[i].marks < minVal) minVal = arr[i].marks;
        if (arr[i].marks > maxVal) maxVal = arr[i].marks;
    }
    long long k = (long long)maxVal - minVal + 1;

    // Warning for very large key ranges
    if (k > 10LL * n) {
        cout << "  [WARNING] Key range k = " << k << " is much larger than n = " << n
            << ". Counting sort wastes memory here (O(n + k) space).\n";
    }

    // Step 2: allocate count[] (zero-initialised) and output[]
    int* count = new int[k]();
    Student* output = new Student[n];

    // Step 3: count occurrences (offset by minVal so negatives are valid indices)
    for (int i = 0; i < n; i++)
        count[arr[i].marks - minVal]++;

    if (verbose) {
        cout << "  count[] BEFORE prefix sums (marks:frequency, non-zero only):\n   ";
        for (int i = 0; i < k; i++)
            if (count[i] != 0) cout << " " << (i + minVal) << ":" << count[i];
        cout << "\n";
    }

    // Step 4: prefix sums -> count[i] = number of elements with key <= i
    for (int i = 1; i < k; i++)
        count[i] += count[i - 1];

    if (verbose) {
        cout << "  count[] AFTER prefix sums (marks:last position + 1, only keys that occur):\n   ";
        int prev = 0;
        for (int i = 0; i < k; i++) {
            if (count[i] != prev) cout << " " << (i + minVal) << ":" << count[i];
            prev = count[i];
        }
        cout << "\n";
    }

    // Step 5: place stably - traverse RIGHT TO LEFT so equal keys keep original order
    for (int i = n - 1; i >= 0; i--) {
        int idx = arr[i].marks - minVal;
        output[--count[idx]] = arr[i];
    }

    // Step 6: copy back and free memory
    for (int i = 0; i < n; i++) arr[i] = output[i];
    delete[] count;
    delete[] output;
}

// Insertion sort (used only as the benchmark baseline)
void insertionSort(Student* arr, int n) {
    for (int i = 1; i < n; i++) {
        Student key = arr[i];
        int j = i - 1;
        while (j >= 0 && arr[j].marks > key.marks) {
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = key;
    }
}

bool isSortedByMarks(const Student* arr, int n) {
    for (int i = 1; i < n; i++)
        if (arr[i - 1].marks > arr[i].marks) return false;
    return true;
}

void printStudents(const Student* arr, int n) {
    for (int i = 0; i < n; i++)
        cout << "  (id=" << arr[i].id << ", marks=" << arr[i].marks << ")" << ((i % 4 == 3) ? "\n" : "");
    if (n % 4 != 0) cout << "\n";
}

// Stability check: for equal marks, IDs must still be in increasing order
// (IDs were assigned in input order, so increasing ID == original order).
bool isStable(const Student* arr, int n) {
    for (int i = 1; i < n; i++)
        if (arr[i - 1].marks == arr[i].marks && arr[i - 1].id > arr[i].id) return false;
    return true;
}

int main() {
    srand((unsigned)time(NULL));

    // ----------------- Main demo: 24 records incl. 6 students with marks = 75 -----------------
    cout << "================ MAIN DEMO (24 records) ================\n";
    int demoMarks[24] = { 75, -20, 90, 75, 0, -50, 150, 75, 33, -20, 75, 120,
                          -5, 75, 60, 90, -50, 10, 75, 150, 0, 42, -20, 99 };
    Student demo[24];
    for (int i = 0; i < 24; i++) { demo[i].id = 1001 + i; demo[i].marks = demoMarks[i]; }

    cout << "Input records:\n";
    printStudents(demo, 24);
    cout << "\nSorting with counting sort...\n";
    countingSort(demo, 24, true);
    cout << "\nSorted output:\n";
    printStudents(demo, 24);
    cout << "\nSorted check : " << (isSortedByMarks(demo, 24) ? "PASS" : "FAIL") << "\n";

    // ----------------- Stability test -----------------
    cout << "\n================ STABILITY TEST ================\n";
    cout << "Students with marks = 75 (original input order of IDs: 1001, 1004, 1008, 1011, 1014, 1019):\n  After sort: ";
    for (int i = 0; i < 24; i++)
        if (demo[i].marks == 75) cout << demo[i].id << " ";
    cout << "\nStability check: " << (isStable(demo, 24) ? "PASS (IDs kept original order)" : "FAIL") << "\n";

    // ----------------- Edge cases -----------------
    cout << "\n================ EDGE CASES ================\n";
    {   // empty array
        Student* e = NULL;
        countingSort(e, 0);
        cout << "Empty array         : handled (no crash)\n";
    }
    {   // single element
        Student s[1] = { {1, 42} };
        countingSort(s, 1);
        cout << "Single element      : " << (s[0].marks == 42 ? "PASS" : "FAIL") << "\n";
    }
    {   // all equal
        Student s[6];
        for (int i = 0; i < 6; i++) { s[i].id = i + 1; s[i].marks = 55; }
        countingSort(s, 6);
        cout << "All elements equal  : " << ((isSortedByMarks(s, 6) && isStable(s, 6)) ? "PASS" : "FAIL") << "\n";
    }
    {   // huge key range
        Student s[5] = { {1, 1000000}, {2, -1000000}, {3, 0}, {4, 500000}, {5, -999999} };
        cout << "Huge key range      :\n";
        countingSort(s, 5);
        cout << "  Result: " << (isSortedByMarks(s, 5) ? "PASS" : "FAIL") << "\n";
    }

    // ----------------- Benchmark -----------------
    cout << "\n================ BENCHMARK (marks in -50..150) ================\n";
    int sizes[3] = { 1000, 10000, 100000 };
    cout << "      n   | Counting sort (ms) | Insertion sort (ms)\n";
    cout << "  --------+--------------------+--------------------\n";
    for (int s = 0; s < 3; s++) {
        int n = sizes[s];
        Student* a = new Student[n];
        Student* b = new Student[n];
        for (int i = 0; i < n; i++) {
            a[i].id = i + 1;
            a[i].marks = rand() % 201 - 50;
            b[i] = a[i];
        }

        clock_t t1 = clock();
        countingSort(a, n);
        clock_t t2 = clock();
        insertionSort(b, n);
        clock_t t3 = clock();

        double ms1 = 1000.0 * (t2 - t1) / CLOCKS_PER_SEC;
        double ms2 = 1000.0 * (t3 - t2) / CLOCKS_PER_SEC;
        cout << "  " << n << "\t  | " << ms1 << "\t\t     | " << ms2
            << "\t   " << ((isSortedByMarks(a, n) && isStable(a, n) && isSortedByMarks(b, n)) ? "PASS" : "FAIL") << "\n";
        delete[] a;
        delete[] b;
    }

    return 0;
}

#include <iostream>
#include <cstdlib>   // rand, srand
#include <ctime>     // clock

using namespace std;

// Helpers
void printArray(const long long* a, int n) {
    cout << "[";
    for (int i = 0; i < n; i++) cout << a[i] << (i + 1 < n ? ", " : "");
    cout << "]";
}

bool isSorted(const long long* a, int n) {
    for (int i = 1; i < n; i++) if (a[i - 1] > a[i]) return false;
    return true;
}
bool isSorted(const int* a, int n) {
    for (int i = 1; i < n; i++) if (a[i - 1] > a[i]) return false;
    return true;
}

// 1) Digit-level stable counting sort on digit (arr[i] / exp) % base
//    (values must be non-negative)
void countingByDigit(long long* arr, int n, long long exp, int base) {
    long long* output = new long long[n];
    int* count = new int[base]();

    for (int i = 0; i < n; i++)
        count[(arr[i] / exp) % base]++;

    for (int i = 1; i < base; i++)           // prefix sums
        count[i] += count[i - 1];

    for (int i = n - 1; i >= 0; i--) {       // right to left => stable
        int d = (int)((arr[i] / exp) % base);
        output[--count[d]] = arr[i];
    }

    for (int i = 0; i < n; i++) arr[i] = output[i];
    delete[] count;
    delete[] output;
}


// 2) Base-10 LSD radix sort for NON-NEGATIVE values.
//    Returns the number of passes performed.

int radixSortBase10(long long* arr, int n, bool verbose = false) {
    if (n <= 1) return 0;
    long long mx = arr[0];
    for (int i = 1; i < n; i++) if (arr[i] > mx) mx = arr[i];

    int passes = 0;
    for (long long exp = 1; mx / exp > 0; exp *= 10) {
        countingByDigit(arr, n, exp, 10);
        passes++;
        if (verbose) {
            cout << "    After pass " << passes << " (exp=" << exp << "): ";
            printArray(arr, n);
            cout << "\n";
        }
    }
    return passes;
}

// 3) Base-10 radix sort that also handles NEGATIVE numbers:
//    split -> sort |negatives| -> reverse -> restore sign -> negatives first
int radixSortWithNegatives(long long* arr, int n, bool verbose = false) {
    long long* neg = new long long[n];
    long long* pos = new long long[n];
    int nn = 0, np = 0;

    for (int i = 0; i < n; i++) {
        if (arr[i] < 0) neg[nn++] = -arr[i];      // store absolute value
        else            pos[np++] = arr[i];
    }

    int passes = 0;
    if (verbose) cout << "  Sorting non-negatives:\n";
    passes += radixSortBase10(pos, np, verbose);
    if (verbose) cout << "  Sorting absolute values of negatives:\n";
    passes += radixSortBase10(neg, nn, verbose);

    int idx = 0;
    for (int i = nn - 1; i >= 0; i--) arr[idx++] = -neg[i];   // reverse + restore sign
    for (int i = 0; i < np; i++)       arr[idx++] = pos[i];

    delete[] neg;
    delete[] pos;
    return passes;
}


// 4) Base-256 LSD radix sort on 32-bit ints: exactly 4 passes.
//    Sign bit flipped (x ^ 0x80000000) so negatives order correctly.

int radixSortBase256(int* arr, int n) {
    if (n <= 1) return 0;
    unsigned int* a = new unsigned int[n];
    unsigned int* b = new unsigned int[n];
    for (int i = 0; i < n; i++) a[i] = (unsigned int)arr[i] ^ 0x80000000u;

    int passes = 0;
    for (int shift = 0; shift < 32; shift += 8) {
        int count[256] = { 0 };
        for (int i = 0; i < n; i++) count[(a[i] >> shift) & 255]++;
        for (int i = 1; i < 256; i++) count[i] += count[i - 1];
        for (int i = n - 1; i >= 0; i--) b[--count[(a[i] >> shift) & 255]] = a[i];
        unsigned int* tmp = a; a = b; b = tmp;      // swap buffers
        passes++;
    }

    for (int i = 0; i < n; i++) arr[i] = (int)(a[i] ^ 0x80000000u);
    delete[] a;     // after 4 swaps 'a' points to the buffer holding the result
    delete[] b;
    return passes;
}


// Quick sort with Lomuto partition (from Lab 12), used for comparison

int lomuto(int* a, int low, int high) {
    int pivot = a[high];
    int i = low - 1;
    for (int j = low; j < high; j++) {
        if (a[j] <= pivot) {
            i++;
            int t = a[i]; a[i] = a[j]; a[j] = t;
        }
    }
    int t = a[i + 1]; a[i + 1] = a[high]; a[high] = t;
    return i + 1;
}
void quickSort(int* a, int low, int high) {
    if (low < high) {
        int p = lomuto(a, low, high);
        quickSort(a, low, p - 1);
        quickSort(a, p + 1, high);
    }
}


// 6) Multi-key date sorting (LSD order: day -> month -> year)

struct Date { int d, m, y; };

// Stable counting sort on one field (0 = day, 1 = month, 2 = year)
void countingByField(Date* arr, int n, int field) {
    int mn = 0, mx = 0;
    // find key range for this field
    for (int i = 0; i < n; i++) {
        int key = (field == 0) ? arr[i].d : (field == 1) ? arr[i].m : arr[i].y;
        if (i == 0 || key < mn) mn = key;
        if (i == 0 || key > mx) mx = key;
    }
    int k = mx - mn + 1;
    int* count = new int[k]();
    Date* output = new Date[n];

    for (int i = 0; i < n; i++) {
        int key = (field == 0) ? arr[i].d : (field == 1) ? arr[i].m : arr[i].y;
        count[key - mn]++;
    }
    for (int i = 1; i < k; i++) count[i] += count[i - 1];
    for (int i = n - 1; i >= 0; i--) {
        int key = (field == 0) ? arr[i].d : (field == 1) ? arr[i].m : arr[i].y;
        output[--count[key - mn]] = arr[i];
    }
    for (int i = 0; i < n; i++) arr[i] = output[i];
    delete[] count;
    delete[] output;
}

void radixSortDates(Date* arr, int n) {
    countingByField(arr, n, 0);   // least significant key: day
    countingByField(arr, n, 1);   // then month
    countingByField(arr, n, 2);   // most significant key: year
}

bool datesSorted(const Date* a, int n) {
    for (int i = 1; i < n; i++) {
        if (a[i - 1].y > a[i].y) return false;
        if (a[i - 1].y == a[i].y && a[i - 1].m > a[i].m) return false;
        if (a[i - 1].y == a[i].y && a[i - 1].m == a[i].m && a[i - 1].d > a[i].d) return false;
    }
    return true;
}

void printDates(const Date* a, int n) {
    for (int i = 0; i < n; i++) {
        cout << "  " << (a[i].d < 10 ? "0" : "") << a[i].d << "/"
            << (a[i].m < 10 ? "0" : "") << a[i].m << "/" << a[i].y
            << ((i % 5 == 4) ? "\n" : "");
    }
    if (n % 5 != 0) cout << "\n";
}

void report(const char* name, bool ok) {
    cout << "  " << name << ": " << (ok ? "PASS" : "FAIL") << "\n";
}


int main() {
    srand((unsigned)time(NULL));

    // ----------------- Part A: base-10, non-negatives, pass-by-pass -----------------
    cout << "================ A) BASE-10 RADIX SORT (non-negative) ================\n";
    long long a1[8] = { 170, 45, 75, 90, 802, 24, 2, 66 };
    cout << "  Input: "; printArray(a1, 8); cout << "\n";
    int p = radixSortBase10(a1, 8, true);
    cout << "  Passes: " << p << "\n";
    report("Sorted check", isSorted(a1, 8));

    // ----------------- Part B: negative-number test -----------------
    cout << "\n================ B) NEGATIVE NUMBERS TEST ================\n";
    long long a2[9] = { 170, -45, 75, -90, 802, 24, -2, 66, 0 };
    cout << "  Input: "; printArray(a2, 9); cout << "\n";
    radixSortWithNegatives(a2, 9, true);
    cout << "  Output: "; printArray(a2, 9); cout << "\n";
    report("Sorted check", isSorted(a2, 9));

    // ----------------- Part C: base-256 result -----------------
    cout << "\n================ C) BASE-256 RADIX SORT ================\n";
    int a3[9] = { 170, -45, 75, -90, 802, 24, -2, 66, 0 };
    cout << "  Input : ";
    for (int i = 0; i < 9; i++) cout << a3[i] << " ";
    int p256 = radixSortBase256(a3, 9);
    cout << "\n  Output: ";
    for (int i = 0; i < 9; i++) cout << a3[i] << " ";
    cout << "\n  Passes: " << p256 << "\n";
    report("Sorted check", isSorted(a3, 9));

    // Extreme values test
    int ex[6] = { 2147483647, -2147483647 - 1, 0, -1, 1, 123456789 };
    radixSortBase256(ex, 6);
    report("Extreme values (INT_MIN / INT_MAX)", isSorted(ex, 6));

    // ----------------- Part D: comparison on n = 100,000 -----------------
    cout << "\n================ D) COMPARISON (n = 100,000 random ints) ================\n";
    const int N = 100000;
    const int REPS = 20;                       // repeat to get measurable times
    int* base = new int[N];
    for (int i = 0; i < N; i++) base[i] = (int)(((unsigned int)rand() << 16) ^ (unsigned int)rand() ^ ((unsigned int)rand() << 31));

    int* w = new int[N];
    long long* w64 = new long long[N];
    int passes10 = 0, passes256 = 0;
    double t10 = 0, t256 = 0, tq = 0;
    bool ok10 = true, ok256 = true, okq = true;

    for (int r = 0; r < REPS; r++) {
        // base 10 (handles negatives)
        for (int i = 0; i < N; i++) w64[i] = base[i];
        clock_t s = clock();
        passes10 = radixSortWithNegatives(w64, N);
        t10 += 1000.0 * (clock() - s) / CLOCKS_PER_SEC;
        ok10 = ok10 && isSorted(w64, N);

        // base 256
        for (int i = 0; i < N; i++) w[i] = base[i];
        s = clock();
        passes256 = radixSortBase256(w, N);
        t256 += 1000.0 * (clock() - s) / CLOCKS_PER_SEC;
        ok256 = ok256 && isSorted(w, N);

        // quick sort (Lab 12)
        for (int i = 0; i < N; i++) w[i] = base[i];
        s = clock();
        quickSort(w, 0, N - 1);
        tq += 1000.0 * (clock() - s) / CLOCKS_PER_SEC;
        okq = okq && isSorted(w, N);
    }

    cout << "  Algorithm          | Passes | Avg time (ms) | Check\n";
    cout << "  -------------------+--------+---------------+------\n";
    cout << "  Radix sort base 10 | " << passes10 << "     | " << t10 / REPS << "\t | " << (ok10 ? "PASS" : "FAIL") << "\n";
    cout << "  Radix sort base 256| " << passes256 << "      | " << t256 / REPS << "\t | " << (ok256 ? "PASS" : "FAIL") << "\n";
    cout << "  Quick sort (Lomuto)| n/a    | " << tq / REPS << "\t | " << (okq ? "PASS" : "FAIL") << "\n";
    cout << "  (Base 10 passes = digit-passes of positives + negatives; memory: count[10] vs count[256])\n";
    delete[] base; delete[] w; delete[] w64;

    // ----------------- Part E: date sorting -----------------
    cout << "\n================ E) MULTI-KEY DATE SORTING ================\n";
    Date dates[16] = {
        {15, 8, 2023}, {1, 1, 2024}, {31, 12, 2022}, {15, 8, 2021}, {5, 3, 2024},
        {15, 3, 2023}, {28, 2, 2022}, {1, 1, 2023},  {30, 6, 2024}, {15, 8, 2023},
        {9, 11, 2021}, {9, 11, 2022}, {12, 12, 2020}, {2, 2, 2024},  {25, 12, 2023}, {14, 8, 1947}
    };
    cout << "  Input:\n";  printDates(dates, 16);
    radixSortDates(dates, 16);
    cout << "  Sorted (day -> month -> year, LSD):\n"; printDates(dates, 16);
    report("Dates sorted check", datesSorted(dates, 16));

    return 0;
}

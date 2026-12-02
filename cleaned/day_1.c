// Ask the system headers to declare POSIX functions, including getline.
#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

// This enum gives names to two integer constants used for array sizes and loop bounds.
enum { CAPACITY = 900, PICKS = 3 };

// One distinct input value and its frequency. size_t is an unsigned integer type
// commonly used for sizes, counts, and array indices.
struct Entry {
    int value;
    size_t count;
};

// Keep the table and its counters together. distinct corresponds to num_numbers
// in the original and total corresponds to count. Only the first distinct slots are in use.
struct Counts {
    struct Entry entries[CAPACITY];
    size_t distinct;
    size_t total;
};

// Record one occurrence. static makes this function private to this source file.
// bool lets the caller check whether recording succeeded. The * in the parameter
// declares a pointer to the caller’s table. counts->total accesses its total field.
static bool record_value(struct Counts *counts, int value)
{
    // Converting -1 to size_t gives its largest value. Another increment would wrap to zero.
    if (counts->total == (size_t)-1) {
        fputs("Input count overflow.\n", stderr);
        return false;
    }
    size_t i = 0;
    while (i < counts->distinct && counts->entries[i].value != value)
        ++i;

    // Reaching the end of the occupied slots means this value is new.
    if (i == counts->distinct) {
        if (i == CAPACITY) {
            fputs("Too many distinct numbers.\n", stderr);
            return false;
        }
        // Build an Entry with the named value field. The omitted count field starts at
        // zero, so the increment below records the first occurrence.
        counts->entries[i] = (struct Entry){ .value = value };
        ++counts->distinct;
    }
    ++counts->entries[i].count;
    ++counts->total;
    return true;
}

// Read decimal integers from one line. cursor points at the next byte to inspect.
// limit points just past the last input byte, so the comparison is safe at the end.
static bool count_line(char *cursor, char *limit, struct Counts *counts)
{
    while (cursor < limit) {
        // *cursor reads the byte at cursor. The cast puts it in the range isspace accepts.
        if (isspace((unsigned char)*cursor)) {
            ++cursor;
            continue;
        }
        char *end;
        // Clear any old conversion error. strtol reads in base 10 and uses &end
        // to tell us where it stopped. In "12 7", it reads 12 and leaves end at
        // the space. The next loop skips that space and reaches 7.
        errno = 0;
        long value = strtol(cursor, &end, 10);
        // Reject a missing number, a value outside long or int range, or trailing junk
        // such as the x in "12x". After these checks, converting value to int is safe.
        if (end == cursor || errno == ERANGE || value < INT_MIN || value > INT_MAX ||
            (end < limit && !isspace((unsigned char)*end))) {
            fputs("Expected a whitespace-separated integer in range.\n", stderr);
            return false;
        }
        if (!record_value(counts, (int)value))
            return false;
        cursor = end;
    }
    return true;
}

// Read whole lines so count_line can check every token. getline returns a
// signed byte count (ssize_t) so it can also use -1 for end of file or failure.
static bool read_counts(FILE *input, struct Counts *counts)
{
    char *line = NULL;
    size_t capacity = 0;
    ssize_t length;
    bool ok = true;
    // With line initially NULL, getline allocates a buffer. Passing both addresses
    // lets it update line and capacity when a longer line needs more space.
    while ((length = getline(&line, &capacity, input)) >= 0) {
        if (!count_line(line, line + length, counts)) {
            ok = false;
            break;
        }
    }
    // Ordinary end of file completes the read. Report any other read failure.
    if (length < 0 && (!feof(input) || ferror(input))) {
        perror("Reading input");
        ok = false;
    }
    // Release the buffer on both success and failure.
    free(line);
    return ok;
}

// Fill the caller’s picks array. void means there is no return value. const
// makes the counts read-only through this pointer. main checks there are enough entries.
static void select_entries(const struct Counts *counts, bool highest,
                           struct Entry picks[PICKS])
{
    // Each call starts with all flags false. These temporary flags take the place
    // of the top and low flags that the original kept in each entry.
    bool selected[CAPACITY] = {false};
    for (size_t rank = 0; rank < PICKS; ++rank) {
        // distinct is one past the last occupied index. Use it to mean “no candidate yet”
        // so the search works with any frequency, including counts above 1000.
        size_t best = counts->distinct;
        for (size_t i = 0; i < counts->distinct; ++i) {
            if (selected[i])
                continue;
            size_t count = counts->entries[i].count;
            // C evaluates || from left to right and stops at the first true condition.
            // The first candidate therefore wins without reading entries[best]. After that,
            // strict comparisons keep the first entry seen when two counts tie.
            if (best == counts->distinct ||
                (highest && count > counts->entries[best].count) ||
                (!highest && count < counts->entries[best].count))
                best = i;
        }
        selected[best] = true;
        picks[rank] = counts->entries[best];
    }
}

// Print the selected values, their frequencies, and their product.
static bool print_result(const char *heading, const struct Entry picks[PICKS])
{
    // Widen the first operand before multiplying. On this machine, two 32-bit
    // int values have a product that fits in a 64-bit long long.
    long long product = (long long)picks[0].value * picks[1].value;
    // GCC stores the multiplication result through &product and reports whether
    // it overflowed. A third factor can exceed even the wider type.
    if (__builtin_mul_overflow(product, picks[2].value, &product)) {
        fprintf(stderr, "%s product overflow.\n", heading);
        return false;
    }
    // The format codes match the argument types. %s prints a string, %d an int,
    // %zu a size_t, and %lld a long long.
    printf("\n%s\n", heading);
    for (size_t i = 0; i < PICKS; ++i)
        printf("number: %d\ncount: %zu\n", picks[i].value, picks[i].count);
    printf("The result is: %lld\n", product);
    return true;
}

// Start here to follow the program from opening the input through printing both rankings.
int main(void)
{
    FILE *input = fopen("input", "r");
    if (!input) {
        perror("input");
        return EXIT_FAILURE;
    }
    // {0} initializes the counters and every entry field to zero. &counts passes
    // the address of this local object so the reading functions can update it.
    struct Counts counts = {0};
    bool ok = read_counts(input, &counts);
    fclose(input);
    // A helper returns false on failure. main converts that to EXIT_FAILURE
    // so the shell can tell the program did not complete successfully.
    if (!ok)
        return EXIT_FAILURE;
    if (counts.distinct < PICKS) {
        fputs("Need at least three distinct numbers.\n", stderr);
        return EXIT_FAILURE;
    }
    printf("Read %zu numbers.\n", counts.total);
    printf("Read %zu unique numbers.\n", counts.distinct);

    struct Entry picks[PICKS];
    select_entries(&counts, true, picks);
    if (!print_result("Challenge 1: Highest Counts", picks))
        return EXIT_FAILURE;
    select_entries(&counts, false, picks);
    if (!print_result("Challenge 2: Lowest Counts", picks))
        return EXIT_FAILURE;
    return EXIT_SUCCESS;
}

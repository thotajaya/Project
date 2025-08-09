#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "cJSON.h" // Correct include

// Convert a character to numeric value in a given base
int char_to_digit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    else if (c >= 'a' && c <= 'z') return c - 'a' + 10;
    else if (c >= 'A' && c <= 'Z') return c - 'A' + 10;
    return -1;
}

// Decode a value from given base to decimal
long long decode_base_to_decimal(const char* value, int base) {
    long long result = 0;
    long long base_power = 1;
    int len = strlen(value);

    for (int i = len - 1; i >= 0; i--) {
        int digit = char_to_digit(value[i]);
        if (digit >= base || digit < 0) {
            printf("Error: Invalid digit '%c' for base %d\n", value[i], base);
            return -1;
        }
        result += digit * base_power;
        base_power *= base;
    }
    return result;
}

// Lagrange interpolation to find constant term at x=0
double lagrange_interpolation_constant(int x[], long long y[], int k) {
    double constant = 0.0;
    for (int i = 0; i < k; i++) {
        double term = (double)y[i];
        for (int j = 0; j < k; j++) {
            if (i != j) {
                term *= (0.0 - x[j]) / (double)(x[i] - x[j]);
            }
        }
        constant += term;
    }
    return constant;
}

// Read JSON file
int parse_json_file(const char* filename, int* n, int* k, int x[], long long y[]) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        printf("Error: Cannot open file %s\n", filename);
        return -1;
    }

    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    fseek(file, 0, SEEK_SET);

    char* json_string = malloc(file_size + 1);
    fread(json_string, 1, file_size, file);
    json_string[file_size] = '\0';
    fclose(file);

    cJSON* json = cJSON_Parse(json_string);
    if (!json) {
        printf("Error: Invalid JSON format\n");
        free(json_string);
        return -1;
    }

    cJSON* keys = cJSON_GetObjectItemCaseSensitive(json, "keys");
    *n = cJSON_GetObjectItemCaseSensitive(keys, "n")->valueint;
    *k = cJSON_GetObjectItemCaseSensitive(keys, "k")->valueint;
    printf("n = %d, k = %d\n", *n, *k);

    int point_count = 0;
    for (int i = 1; i <= *n; i++) {
        char key[10];
        sprintf(key, "%d", i);

        cJSON* point = cJSON_GetObjectItemCaseSensitive(json, key);
        if (point && point_count < *k) {
            cJSON* base_item = cJSON_GetObjectItemCaseSensitive(point, "base");
            cJSON* value_item = cJSON_GetObjectItemCaseSensitive(point, "value");

            if (base_item && value_item) {
                int base = atoi(base_item->valuestring);
                const char* value = value_item->valuestring;

                x[point_count] = i;
                y[point_count] = decode_base_to_decimal(value, base);

                printf("Point %d: x = %d, y = %lld (decoded from base %d: %s)\n",
                       point_count + 1, x[point_count], y[point_count], base, value);

                point_count++;
            }
        }
    }

    cJSON_Delete(json);
    free(json_string);
    return point_count;
}

// Manual input mode
int manual_input_mode(int* n, int* k, int x[], long long y[]) {
    printf("Manual input mode\n");
    printf("Enter n (total points): ");
    scanf("%d", n);
    printf("Enter k (minimum points needed): ");
    scanf("%d", k);

    printf("\nEnter %d points:\n", *k);
    for (int i = 0; i < *k; i++) {
        int base;
        char value[100];

        printf("Point %d:\n", i + 1);
        printf("  x: ");
        scanf("%d", &x[i]);
        printf("  base: ");
        scanf("%d", &base);
        printf("  encoded value: ");
        scanf("%s", value);

        y[i] = decode_base_to_decimal(value, base);
        printf("  decoded y: %lld\n", y[i]);
    }
    return *k;
}

int main() {
    int n, k;
    int x[20];
    long long y[20];

    printf("Shamir's Secret Sharing - Polynomial Interpolation\n");
    printf("=====================================================\n\n");

    int point_count = parse_json_file("input.json", &n, &k, x, y);
    if (point_count < 0) {
        printf("JSON file not found or invalid. Switching to manual input.\n\n");
        point_count = manual_input_mode(&n, &k, x, y);
    }

    if (point_count < k) {
        printf("Error: Not enough points to solve the polynomial\n");
        return 1;
    }

    printf("\n=====================================================\n");
    printf("Using %d points for interpolation:\n", k);
    for (int i = 0; i < k; i++) {
        printf("(%d, %lld)\n", x[i], y[i]);
    }

    double secret = lagrange_interpolation_constant(x, y, k);
    printf("\n=====================================================\n");
    printf("SECRET (constant term c): %.0f\n", secret);
    printf("=====================================================\n");

    return 0;
}

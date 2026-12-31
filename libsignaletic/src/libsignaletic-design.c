#include <libsignaletic-design.h>

struct sig_design_RemezWorkspace* sig_design_RemezWorkspace_new(
    struct sig_Allocator* allocator, struct sig_Status* status) {
    struct sig_design_RemezWorkspace* self = sig_MALLOC(allocator,
        struct sig_design_RemezWorkspace);
    sig_Status_reportResult(status, self == NULL ? SIG_ERROR_OUT_OF_MEMORY :
        SIG_RESULT_SUCCESS);

    return self;
}

void sig_design_RemezWorkspace_destroy(struct sig_Allocator* allocator,
    struct sig_design_RemezWorkspace* self) {
    allocator->impl->free(allocator, self);
}

static size_t sig_design_findPivotRow(const double* augmented, size_t size,
    size_t column) {
    const size_t numColumns = size + 1;
    size_t pivot = column;

    for (size_t row = column + 1; row < size; row++) {
        if (fabs(augmented[row * numColumns + column]) >
            fabs(augmented[pivot * numColumns + column])) {
            pivot = row;
        }
    }

    return pivot;
}

static void sig_design_swapRows(double* augmented, size_t numColumns,
    size_t first, size_t second) {
    for (size_t column = 0; column < numColumns; column++) {
        double value = augmented[first * numColumns + column];
        augmented[first * numColumns + column] =
            augmented[second * numColumns + column];
        augmented[second * numColumns + column] = value;
    }
}

static void sig_design_eliminateColumn(double* augmented, size_t size,
    size_t column) {
    const size_t numColumns = size + 1;
    const double* pivotRow = &augmented[column * numColumns];

    for (size_t row = column + 1; row < size; row++) {
        double* target = &augmented[row * numColumns];
        const double scale = target[column] / pivotRow[column];

        for (size_t i = column; i < numColumns; i++) {
            target[i] -= scale * pivotRow[i];
        }
    }
}

static void sig_design_backSubstitute(const double* augmented, size_t size,
    double* solution) {
    const size_t numColumns = size + 1;

    for (size_t i = size; i > 0; i--) {
        const size_t row = i - 1;
        const double* source = &augmented[row * numColumns];
        double sum = source[size];

        for (size_t column = row + 1; column < size; column++) {
            sum -= source[column] * solution[column];
        }

        solution[row] = sum / source[row];
    }
}

void sig_design_solveLinearSystem(double* SIG_RESTRICT augmented, size_t size,
    double* SIG_RESTRICT solution, struct sig_Status* status) {
    const size_t numColumns = size + 1;

    for (size_t column = 0; column < size; column++) {
        size_t pivot = sig_design_findPivotRow(augmented, size, column);
        if (augmented[pivot * numColumns + column] == 0.0) {
            sig_Status_reportResult(status, SIG_ERROR_INVALID_ARGUMENT);
            return;
        }

        sig_design_swapRows(augmented, numColumns, column, pivot);
        sig_design_eliminateColumn(augmented, size, column);
    }

    sig_design_backSubstitute(augmented, size, solution);
    sig_Status_reportResult(status, SIG_RESULT_SUCCESS);
}

double sig_design_passbandEdge(size_t stageIndex) {
    return 2.0 * sig_design_PI * sig_design_PASSBAND_EDGE /
        (double) ((size_t) 2 << stageIndex);
}

/**
 * @brief Calculates the zero-phase response of a half-band FIR filter.
 *
 * The centre tap is 0.5. taps[k] is twice the filter's tap at an offset of
 * 2k + 1 from the centre.
 *
 * @param taps the filter's table
 * @param numTaps the number of values in the table
 * @param frequency the frequency, in radians per sample
 * @return double the response, as a linear gain that can be negative
 */
static double sig_design_halfbandFIR_response(const float* taps,
    size_t numTaps, double frequency) {
    double sum = 0.5;

    for (size_t k = 0; k < numTaps; k++) {
        sum += (double) taps[k] * cos((double) (2 * k + 1) * frequency);
    }

    return sum;
}

/**
 * @brief Calculates the phase of the allpass section
 * (a + z^-2) / (1 + a * z^-2).
 *
 * @param a the section's coefficient
 * @param frequency the frequency, in radians per sample
 * @return double the phase, in radians
 */
static double sig_design_allpassPhase(double a, double frequency) {
    return -2.0 * frequency + 2.0 * atan2(a * sin(2.0 * frequency),
        1.0 + a * cos(2.0 * frequency));
}

/**
 * @brief Calculates the response of a two-path allpass half-band filter.
 *
 * This is the cosine of half the phase difference between the filter's
 * branches. The even-indexed coefficients form one branch. The odd-indexed
 * coefficients form the other, which is also delayed by one sample.
 *
 * @param coefficients the filter's table
 * @param numCoefficients the number of values in the table
 * @param frequency the frequency, in radians per sample
 * @return double the response, as a linear gain that can be negative
 */
static double sig_design_halfbandIIR_response(const float* coefficients,
    size_t numCoefficients, double frequency) {
    double difference = frequency;

    for (size_t i = 0; i < numCoefficients; i++) {
        double phase = sig_design_allpassPhase((double) coefficients[i],
            frequency);
        difference += i % 2 == 0 ? phase : -phase;
    }

    return cos(0.5 * difference);
}

double sig_design_halfband_response(enum sig_filter_HalfbandType type,
    const float* coefficients, size_t numCoefficients, double frequency) {
    if (type == SIG_FILTER_HALFBAND_IIR) {
        return sig_design_halfbandIIR_response(coefficients, numCoefficients,
            frequency);
    }

    return sig_design_halfbandFIR_response(coefficients, numCoefficients,
        frequency);
}

double sig_design_halfband_passbandDeviation(
    enum sig_filter_HalfbandType type, const float* coefficients,
    size_t numCoefficients, size_t stageIndex) {
    const double edge = sig_design_passbandEdge(stageIndex);
    double deviation = 0.0;

    for (size_t i = 0; i <= sig_design_MEASUREMENT_GRID_SIZE; i++) {
        double frequency = edge * (double) i /
            (double) sig_design_MEASUREMENT_GRID_SIZE;
        double gain = fabs(sig_design_halfband_response(type, coefficients,
            numCoefficients, frequency));
        deviation = fmax(deviation, fabs(gain - 1.0));
    }

    return deviation;
}

double sig_design_halfband_stopbandDeviation(
    enum sig_filter_HalfbandType type, const float* coefficients,
    size_t numCoefficients, size_t stageIndex) {
    const double edge = sig_design_passbandEdge(stageIndex);
    double deviation = 0.0;

    for (size_t i = 0; i <= sig_design_MEASUREMENT_GRID_SIZE; i++) {
        double frequency = sig_design_PI - edge * (double) i /
            (double) sig_design_MEASUREMENT_GRID_SIZE;
        double gain = fabs(sig_design_halfband_response(type, coefficients,
            numCoefficients, frequency));
        deviation = fmax(deviation, gain);
    }

    return deviation;
}

static double sig_design_decibels(double gain) {
    return 20.0 * log10(gain);
}

static double sig_design_sign(double value) {
    return (double) (value > 0.0) - (double) (value < 0.0);
}

/**
 * @brief Calculates the amplitude of a symmetric filter with an even number of
 * taps.
 *
 * This is the sum of coefficients[k] * cos((k + 1/2) * frequency).
 *
 * @param coefficients the filter's coefficients
 * @param numCoefficients the number of coefficients
 * @param frequency the frequency, in radians per sample
 * @return double the amplitude, as a linear gain that can be negative
 */
static double sig_design_remez_amplitude(const double* coefficients,
    size_t numCoefficients, double frequency) {
    double sum = 0.0;

    for (size_t k = 0; k < numCoefficients; k++) {
        sum += coefficients[k] * cos(((double) k + 0.5) * frequency);
    }

    return sum;
}

/**
 * @brief Writes one equation for each extremal point to the workspace's matrix.
 *
 * Each equation states that the amplitude at the point, plus or minus the
 * deviation, equals one.
 *
 * @param workspace the working memory
 * @param numCoefficients the number of coefficients
 * @param edge the band's edge, in radians per sample
 */
static void sig_design_remez_fillSystem(
    struct sig_design_RemezWorkspace* workspace, size_t numCoefficients,
    double edge) {
    const size_t count = numCoefficients + 1;
    const size_t numColumns = count + 1;

    for (size_t i = 0; i < count; i++) {
        double* row = &workspace->matrix[i * numColumns];
        double frequency = edge * (double) workspace->points[i] /
            (double) sig_design_REMEZ_GRID_SIZE;

        for (size_t k = 0; k < numCoefficients; k++) {
            row[k] = cos(((double) k + 0.5) * frequency);
        }

        row[numCoefficients] = i % 2 == 0 ? 1.0 : -1.0;
        row[count] = 1.0;
    }
}

/**
 * @brief Measures the error of the workspace's solution at every grid point.
 *
 * @param workspace the working memory
 * @param numCoefficients the number of coefficients
 * @param edge the band's edge, in radians per sample
 * @return double the largest magnitude of the error
 */
static double sig_design_remez_measureError(
    struct sig_design_RemezWorkspace* workspace, size_t numCoefficients,
    double edge) {
    double worst = 0.0;

    for (size_t i = 0; i <= sig_design_REMEZ_GRID_SIZE; i++) {
        double frequency = edge * (double) i /
            (double) sig_design_REMEZ_GRID_SIZE;
        workspace->error[i] = 1.0 - sig_design_remez_amplitude(
            workspace->solution, numCoefficients, frequency);
        worst = fmax(worst, fabs(workspace->error[i]));
    }

    return worst;
}

/**
 * @brief Finds the alternating extrema of the error.
 *
 * If several extrema in a row have the same sign, only the largest is kept.
 *
 * @param error the error at each grid point
 * @param length the number of grid points
 * @param extrema an array that receives the grid indices of the extrema
 * @return size_t the number of extrema
 */
static size_t sig_design_remez_findExtrema(const double* error, size_t length,
    size_t* extrema) {
    const size_t last = length - 1;
    size_t numExtrema = 0;

    for (size_t i = 0; i <= last; i++) {
        const double sign = sig_design_sign(error[i]);
        const double size = sign * error[i];
        bool risesFromLeft = i == 0 || size >= sign * error[i - 1];
        bool fallsToRight = i == last || size > sign * error[i + 1];
        if (!risesFromLeft || !fallsToRight) {
            continue;
        }

        if (numExtrema > 0 &&
            sig_design_sign(error[extrema[numExtrema - 1]]) == sign) {
            if (size > fabs(error[extrema[numExtrema - 1]])) {
                extrema[numExtrema - 1] = i;
            }
        } else {
            extrema[numExtrema] = i;
            numExtrema++;
        }
    }

    return numExtrema;
}

/**
 * @brief Replaces the extremal points with the error's alternating extrema.
 *
 * If there are more extrema than points, the smaller of the first and the last
 * is discarded until the numbers match.
 *
 * @param workspace the working memory
 * @param count the number of extremal points
 * @return bool false if there are too few extrema
 */
static bool sig_design_remez_exchangePoints(
    struct sig_design_RemezWorkspace* workspace, size_t count) {
    const double* error = workspace->error;
    const size_t* extrema = workspace->extrema;
    size_t numExtrema = sig_design_remez_findExtrema(error,
        sig_design_REMEZ_GRID_SIZE + 1, workspace->extrema);
    size_t first = 0;

    while (numExtrema > count) {
        double firstSize = fabs(error[extrema[first]]);
        double lastSize = fabs(error[extrema[first + numExtrema - 1]]);
        if (firstSize < lastSize) {
            first++;
        }
        numExtrema--;
    }

    if (numExtrema < count) {
        return false;
    }

    for (size_t i = 0; i < count; i++) {
        workspace->points[i] = extrema[first + i];
    }

    return true;
}

void sig_design_remezOneBand(
    struct sig_design_RemezWorkspace* workspace, size_t numCoefficients,
    double edge, double* coefficients, struct sig_Status* status) {
    const size_t count = numCoefficients + 1;
    struct sig_Status solveStatus;

    if (numCoefficients == 0) {
        sig_Status_reportResult(status, SIG_ERROR_INVALID_ARGUMENT);
        return;
    }

    if (numCoefficients > sig_design_MAX_COEFFICIENTS) {
        sig_Status_reportResult(status, SIG_ERROR_EXCEEDS_CAPACITY);
        return;
    }

    for (size_t i = 0; i < count; i++) {
        workspace->points[i] = (size_t) floor(
            (double) (sig_design_REMEZ_GRID_SIZE * i) /
            (double) numCoefficients + 0.5);
    }

    for (size_t i = 0; i < sig_design_REMEZ_MAX_ITERATIONS; i++) {
        sig_design_remez_fillSystem(workspace, numCoefficients, edge);
        sig_Status_init(&solveStatus);
        sig_design_solveLinearSystem(workspace->matrix, count,
            workspace->solution, &solveStatus);
        if (solveStatus.result != SIG_RESULT_SUCCESS) {
            break;
        }

        double deviation = fabs(workspace->solution[numCoefficients]);
        double worst = sig_design_remez_measureError(workspace,
            numCoefficients, edge);
        if (worst - deviation <= 1e-9 * deviation) {
            for (size_t k = 0; k < numCoefficients; k++) {
                coefficients[k] = workspace->solution[k];
            }

            sig_Status_reportResult(status, SIG_RESULT_SUCCESS);
            return;
        }

        if (!sig_design_remez_exchangePoints(workspace, count)) {
            break;
        }
    }

    sig_Status_reportResult(status, SIG_ERROR_INVALID_ARGUMENT);
}

static size_t sig_design_halfbandFIR_designStage(
    struct sig_design_RemezWorkspace* workspace, size_t stageIndex,
    double attenuation, float* taps, size_t capacity,
    struct sig_Status* status) {
    const double edge = 2.0 * sig_design_passbandEdge(stageIndex);
    double exact[sig_design_MAX_COEFFICIENTS];
    struct sig_Status remezStatus;

    for (size_t numTaps = 2; numTaps <= capacity &&
        numTaps <= sig_design_MAX_COEFFICIENTS; numTaps++) {
        sig_Status_init(&remezStatus);
        sig_design_remezOneBand(workspace, numTaps, edge, exact,
            &remezStatus);
        if (remezStatus.result != SIG_RESULT_SUCCESS) {
            sig_Status_reportResult(status, remezStatus.result);
            return 0;
        }

        // The exchange's coefficients are four times the half-band taps.
        for (size_t k = 0; k < numTaps; k++) {
            taps[k] = (float) (0.5 * exact[k]);
        }

        double stopband = sig_design_halfband_stopbandDeviation(
            SIG_FILTER_HALFBAND_FIR, taps, numTaps, stageIndex);
        if (sig_design_decibels(stopband) <= -attenuation) {
            sig_Status_reportResult(status, SIG_RESULT_SUCCESS);
            return numTaps;
        }
    }

    sig_Status_reportResult(status, SIG_ERROR_EXCEEDS_CAPACITY);
    return 0;
}

/**
 * @brief Calculates one allpass coefficient of an elliptic half-band filter.
 *
 * @param k the filter's selectivity
 * @param q the filter's nome
 * @param order the filter's order
 * @param index the coefficient's index, which counts from 1
 * @return double the coefficient
 */
static double sig_design_ellipticCoefficient(double k, double q, size_t order,
    size_t index) {
    const size_t numTerms = 50;
    const double angle = (double) index * sig_design_PI / (double) order;
    double numerator = 0.0;
    double denominator = 0.5;

    // The two sums are truncated theta-function series. For every transition
    // width, their terms fall below the precision of a double long before the
    // last one.
    for (size_t i = 0; i < numTerms; i++) {
        const double sign = i % 2 == 0 ? 1.0 : -1.0;
        numerator += sign * pow(q, (double) (i * (i + 1))) *
            sin((double) (2 * i + 1) * angle);
        denominator -= sign * pow(q, (double) ((i + 1) * (i + 1))) *
            cos((double) (2 * (i + 1)) * angle);
    }

    const double ratio = numerator * pow(q, 0.25) / denominator;
    const double ratioSquared = ratio * ratio;
    const double x = sqrt((1.0 - ratioSquared * k) *
        (1.0 - ratioSquared / k)) / (1.0 + ratioSquared);

    return (1.0 - x) / (1.0 + x);
}

void sig_design_ellipticHalfband(size_t numCoefficients,
    double transition, double* coefficients) {
    const double tangent = tan((1.0 - 2.0 * transition) * sig_design_PI / 4.0);
    const double k = tangent * tangent;
    const double root = pow(1.0 - k * k, 0.25);
    const double e = 0.5 * (1.0 - root) / (1.0 + root);
    const double e4 = e * e * e * e;
    const double q = e * (1.0 + e4 * (2.0 + e4 * (15.0 + 150.0 * e4)));
    const size_t order = 2 * numCoefficients + 1;

    for (size_t i = 0; i < numCoefficients; i++) {
        coefficients[i] = sig_design_ellipticCoefficient(k, q, order, i + 1);
    }
}

static size_t sig_design_halfbandIIR_designStage(size_t stageIndex,
    double attenuation, float* coefficients, size_t capacity,
    struct sig_Status* status) {
    const double transition = 0.5 -
        sig_design_passbandEdge(stageIndex) / sig_design_PI;
    double exact[sig_design_MAX_COEFFICIENTS];

    for (size_t numCoefficients = 1; numCoefficients <= capacity &&
        numCoefficients <= sig_design_MAX_COEFFICIENTS; numCoefficients++) {
        sig_design_ellipticHalfband(numCoefficients, transition, exact);
        for (size_t i = 0; i < numCoefficients; i++) {
            coefficients[i] = (float) exact[i];
        }

        double stopband = sig_design_halfband_stopbandDeviation(
            SIG_FILTER_HALFBAND_IIR, coefficients, numCoefficients,
            stageIndex);
        if (sig_design_decibels(stopband) <= -attenuation) {
            sig_Status_reportResult(status, SIG_RESULT_SUCCESS);
            return numCoefficients;
        }
    }

    sig_Status_reportResult(status, SIG_ERROR_EXCEEDS_CAPACITY);
    return 0;
}

size_t sig_design_halfband_designStage(
    struct sig_design_RemezWorkspace* workspace,
    enum sig_filter_HalfbandType type, size_t stageIndex, double attenuation,
    float* coefficients, size_t capacity, struct sig_Status* status) {
    if (type == SIG_FILTER_HALFBAND_IIR) {
        return sig_design_halfbandIIR_designStage(stageIndex, attenuation,
            coefficients, capacity, status);
    }

    return sig_design_halfbandFIR_designStage(workspace, stageIndex,
        attenuation, coefficients, capacity, status);
}

void sig_design_oversamplingDesign(
    struct sig_design_RemezWorkspace* workspace,
    enum sig_filter_HalfbandType type, double attenuation, float* storage,
    size_t capacity, struct sig_filter_OversamplingDesign* design,
    struct sig_Status* status) {
    struct sig_Status stageStatus;
    size_t numStored = 0;
    design->type = type;

    for (size_t i = 0; i < sig_OVERSAMPLING_MAX_STAGES; i++) {
        sig_Status_init(&stageStatus);
        size_t numCoefficients = sig_design_halfband_designStage(workspace,
            type, i, attenuation, &storage[numStored], capacity - numStored,
            &stageStatus);
        if (stageStatus.result != SIG_RESULT_SUCCESS) {
            sig_Status_reportResult(status, stageStatus.result);
            return;
        }

        design->stages[i].coefficients = &storage[numStored];
        design->stages[i].numCoefficients = numCoefficients;
        numStored += numCoefficients;
    }

    sig_Status_reportResult(status, SIG_RESULT_SUCCESS);
}

double sig_design_roundTripGain(
    const struct sig_filter_OversamplingDesign* design, size_t numStages,
    double frequency) {
    double gain = 0.0;

    for (size_t i = 0; i < numStages; i++) {
        const struct sig_filter_HalfbandStage* stage = &design->stages[i];
        double stageFrequency = frequency / (double) ((size_t) 2 << i);
        double response = sig_design_halfband_response(design->type,
            stage->coefficients, stage->numCoefficients, stageFrequency);
        gain += 2.0 * sig_design_decibels(fabs(response));
    }

    return gain;
}

double sig_design_roundTripRipple(
    const struct sig_filter_OversamplingDesign* design, size_t numStages) {
    const double edge = 2.0 * sig_design_PI * sig_design_PASSBAND_EDGE;
    double ripple = 0.0;

    for (size_t i = 0; i <= sig_design_MEASUREMENT_GRID_SIZE; i++) {
        double frequency = edge * (double) i /
            (double) sig_design_MEASUREMENT_GRID_SIZE;
        ripple = fmax(ripple, fabs(sig_design_roundTripGain(design,
            numStages, frequency)));
    }

    return ripple;
}

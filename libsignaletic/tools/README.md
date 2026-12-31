# Signaletic Tools

These tools print Signaletic's vocabulary of Signal types as JSON, and generate and check the oversampling filter tables.

Signaletic's native build scripts compile the C tools on macOS and Linux. The tools are not currently supported on Windows. Build them from the `libsignaletic` directory:

```sh
sh compile.sh
```

## Printing the vocabulary

A vocabulary contains a list of all the built-in Signal types. The vocabulary printer writes the vocabulary to standard output as JSON. 

A type's entry contains:

1. the C name of its specification
2. the names, rates, and default values of its inputs and parameters
3. the names and rates of its outputs

Run the vocabulary printer from the `libsignaletic` directory:

```sh
build/native/print-vocabulary
```

## Regenerating the oversampling tables

Run the generator from the `libsignaletic` directory:

```sh
build/native/generate-oversampling-tables src/oversampling-tables.inc
```

Run the native tests from the `libsignaletic` directory. The generator's tests compare the library's tables with the generator's output:

```sh
sh run-tests.sh
```

## Comparing the oversampling tables with scipy

The comparison needs Python 3 with numpy and scipy. It has been tested with Python 3.12 and 3.15, numpy 2.5.5, and scipy 1.18.1.

Create a Python environment from the `libsignaletic` directory:

```sh
python3 -m venv build/venv
```

Install numpy and scipy into the environment:

```sh
build/venv/bin/python -m pip install numpy scipy
```

Run the comparison from the `libsignaletic` directory:

```sh
build/venv/bin/python tools/compare-oversampling-tables.py src/oversampling-tables.inc
```

The script displays the largest difference between a stage's table and the scipy design, as well as the stopband of each FIR table. It exits with an error if any value differs from scipy's by more than 1e-6.

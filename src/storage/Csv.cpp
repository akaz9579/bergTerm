// Owner: Adib Rouf
#include "storage/Csv.h"

#include <cmath>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace csv {

namespace {

// Builds the "<path>:<line>: <problem>" message every CSV error uses.
std::runtime_error errorAt(const std::string& path, int line, const std::string& problem) {
    return std::runtime_error(path + ":" + std::to_string(line) + ": " + problem);
}

}  // namespace

Row splitLine(const std::string& line, char delimiter) {
    std::string clean = line;
    // Files saved on Windows end each line with \r\n; getline leaves the \r behind.
    if (!clean.empty() && clean.back() == '\r') {
        clean.pop_back();
    }

    Row fields;
    std::stringstream stream(clean);
    std::string field;
    while (std::getline(stream, field, delimiter)) {
        fields.push_back(field);
    }
    // getline stops without producing a field after a final delimiter, so add it.
    if (!clean.empty() && clean.back() == delimiter) {
        fields.push_back("");
    }
    return fields;
}

std::vector<Row> readFile(const std::string& path, const Row& expectedHeader, char delimiter) {
    std::ifstream in(path);
    if (!in) {
        throw std::runtime_error(path + ": cannot open file");
    }

    std::string line;
    if (!std::getline(in, line)) {
        throw errorAt(path, 1, "file is empty, expected a header line");
    }
    if (splitLine(line, delimiter) != expectedHeader) {
        std::string found = line;
        if (!found.empty() && found.back() == '\r') {
            found.pop_back();
        }
        throw errorAt(path, 1, "unexpected header '" + found + "'");
    }

    // Blank lines are allowed only at the end of the file. Callers count line
    // numbers as row index + 2, which is only true if no row was skipped.
    std::vector<Row> rows;
    int lineNumber = 1;
    int firstBlankLine = 0;  // 0 means no blank line seen yet
    while (std::getline(in, line)) {
        ++lineNumber;
        if (line.empty() || line == "\r") {
            if (firstBlankLine == 0) {
                firstBlankLine = lineNumber;
            }
            continue;
        }
        if (firstBlankLine != 0) {
            throw errorAt(path, firstBlankLine, "blank line before the end of the file");
        }
        Row row = splitLine(line, delimiter);
        if (row.size() != expectedHeader.size()) {
            throw errorAt(path, lineNumber,
                          "expected " + std::to_string(expectedHeader.size()) + " fields, found " +
                              std::to_string(row.size()));
        }
        rows.push_back(row);
    }
    return rows;
}

namespace {

// Writes the header and rows to path, replacing it. Throws if anything fails.
void writeRows(const std::string& path, const Row& header, const std::vector<Row>& rows) {
    std::ofstream out(path);
    if (!out) {
        throw std::runtime_error(path + ": cannot write file");
    }
    // Lambda: writes one row; captures out by reference because streams cannot be copied.
    auto writeRow = [&out](const Row& row) {
        for (std::size_t i = 0; i < row.size(); ++i) {
            if (i > 0) {
                out << ',';
            }
            out << row[i];
        }
        out << '\n';
    };
    writeRow(header);
    for (const Row& row : rows) {
        writeRow(row);
    }
    out.flush();
    if (!out) {
        throw std::runtime_error(path + ": write failed (disk full?)");
    }
}

}  // namespace

void writeFile(const std::string& path, const Row& header, const std::vector<Row>& rows) {
    // Write to a temporary file, then rename it over the real one. A crash or a
    // full disk mid-write leaves the old file untouched instead of half-written.
    const std::string tempPath = path + ".tmp";
    writeRows(tempPath, header, rows);
    std::error_code error;
    std::filesystem::rename(tempPath, path, error);
    if (error) {
        throw std::runtime_error(path + ": cannot replace file: " + error.message());
    }
}

double toDouble(const std::string& field, const std::string& path, int line) {
    try {
        std::size_t used = 0;
        double value = std::stod(field, &used);
        // stod stops at the first bad character, so "12x" parses as 12; check it used the whole field.
        // isfinite rejects "nan" and "inf", which stod accepts but are not prices.
        if (used != field.size() || !std::isfinite(value)) {
            throw errorAt(path, line, "not a number: '" + field + "'");
        }
        return value;
    } catch (const std::invalid_argument&) {
        throw errorAt(path, line, "not a number: '" + field + "'");
    } catch (const std::out_of_range&) {
        throw errorAt(path, line, "number out of range: '" + field + "'");
    }
}

int toInt(const std::string& field, const std::string& path, int line) {
    try {
        std::size_t used = 0;
        int value = std::stoi(field, &used);
        if (used != field.size()) {
            throw errorAt(path, line, "not a whole number: '" + field + "'");
        }
        return value;
    } catch (const std::invalid_argument&) {
        throw errorAt(path, line, "not a whole number: '" + field + "'");
    } catch (const std::out_of_range&) {
        throw errorAt(path, line, "number out of range: '" + field + "'");
    }
}

}  // namespace csv

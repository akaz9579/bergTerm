// Owner: Adib Rouf
// Minimal CSV reading and writing with fstream and stringstream.
// Fields may not contain the delimiter or quotes. The sample data uses commas;
// live data from tools/fetch.py uses tabs, because company names contain commas.
// Used by CsvDataSource (Adib) and StorageRepository (Raby).
#pragma once

#include <string>
#include <vector>

namespace csv {

using Row = std::vector<std::string>;

// Splits one line on the delimiter. "a,b,,c" gives {"a", "b", "", "c"}.
Row splitLine(const std::string& line, char delimiter = ',');

// Reads a whole file, checks that the first line equals expectedHeader and
// that every row has the same number of fields, and returns the rows after
// the header. Blank lines are allowed only at the end, so row i is always on
// line i + 2. Throws std::runtime_error("<path>:<line>: <problem>") otherwise.
std::vector<Row> readFile(const std::string& path, const Row& expectedHeader, char delimiter = ',');

// Writes the header and rows, replacing the file. Throws std::runtime_error if it cannot open it.
void writeFile(const std::string& path, const Row& header, const std::vector<Row>& rows);

// Converts a field to double or int. Throws std::runtime_error("<path>:<line>: ...") if it is not a number.
double toDouble(const std::string& field, const std::string& path, int line);
int toInt(const std::string& field, const std::string& path, int line);

}  // namespace csv

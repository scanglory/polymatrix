#pragma once
#include "Matrix.h"
#include <fstream>
#include <iomanip>
#include <sstream>

// File I/O only before starting audio or after detaching the callback.
inline bool readPatch(std::istream &input, Matrix &m) {
  Matrix draft;
  std::string line;
  while (std::getline(input, line)) {
    std::istringstream stream(line.substr(0, line.find('#')));
    std::string src, dst, extra;
    float value;
    if (!(stream >> src))
      continue;
    if (!(stream >> dst >> value) || stream >> extra)
      return false;
    auto index = [](const auto &names, const std::string &name) {
      return unsigned(std::find(names.begin(), names.end(), name) -
                      names.begin());
    };
    if (!draft.set(index(Matrix::sources, src), index(Matrix::targets, dst),
                   value))
      return false;
  }
  if (!input.eof() || input.bad())
    return false;
  m = draft;
  return true;
}
inline void printPatch(std::ostream &out, const Matrix &m) {
  out << std::setprecision(9);
  for (unsigned i = 0; i < m.sources.size(); ++i)
    for (unsigned j = 0; j < m.targets.size(); ++j)
      if (m.depth[i][j] != 0)
        out << m.sources[i] << " " << m.targets[j] << " " << m.depth[i][j]
            << "\n";
}

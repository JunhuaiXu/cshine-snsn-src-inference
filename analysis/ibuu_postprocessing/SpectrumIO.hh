#ifndef CSHINE_SRC_INFERENCE_SPECTRUM_IO_HH
#define CSHINE_SRC_INFERENCE_SPECTRUM_IO_HH

#include <TGraph.h>
#include <TSystem.h>

#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace cshine_src {

struct Spectrum {
  std::vector<double> energy;
  std::vector<double> value;
};

struct SpectrumEntry {
  std::string path;
  std::string label;
  double scale = 1.0;
};

inline std::string Trim(const std::string& input) {
  const std::string whitespace = " \t\r\n";
  const std::size_t first = input.find_first_not_of(whitespace);
  if (first == std::string::npos) {
    return "";
  }
  const std::size_t last = input.find_last_not_of(whitespace);
  return input.substr(first, last - first + 1);
}

inline Spectrum ReadTwoColumnSpectrum(const std::string& path) {
  std::ifstream stream(path);
  if (!stream) {
    throw std::runtime_error("Cannot open spectrum: " + path);
  }

  Spectrum spectrum;
  std::string line;
  std::size_t line_number = 0;
  while (std::getline(stream, line)) {
    ++line_number;
    line = Trim(line);
    if (line.empty() || line[0] == '#') {
      continue;
    }

    std::istringstream row(line);
    double energy = 0.0;
    double value = 0.0;
    if (!(row >> energy >> value) || !std::isfinite(energy) ||
        !std::isfinite(value)) {
      throw std::runtime_error("Malformed spectrum row " +
                               std::to_string(line_number) + " in " + path);
    }
    if (!spectrum.energy.empty() && energy <= spectrum.energy.back()) {
      throw std::runtime_error("Energy values are not strictly increasing in " +
                               path);
    }
    spectrum.energy.push_back(energy);
    spectrum.value.push_back(value);
  }

  if (spectrum.energy.empty()) {
    throw std::runtime_error("Spectrum contains no data rows: " + path);
  }
  return spectrum;
}

inline std::string ParentDirectory(const std::string& path) {
  const std::size_t slash = path.find_last_of('/');
  if (slash == std::string::npos) {
    return ".";
  }
  if (slash == 0) {
    return "/";
  }
  return path.substr(0, slash);
}

inline bool IsAbsolutePath(const std::string& path) {
  return !path.empty() && path[0] == '/';
}

inline std::vector<SpectrumEntry> ReadSpectrumManifest(
    const std::string& manifest_path) {
  std::ifstream stream(manifest_path);
  if (!stream) {
    throw std::runtime_error("Cannot open spectrum manifest: " + manifest_path);
  }

  const std::string base = ParentDirectory(manifest_path);
  std::vector<SpectrumEntry> entries;
  std::string line;
  std::size_t line_number = 0;
  while (std::getline(stream, line)) {
    ++line_number;
    line = Trim(line);
    if (line.empty() || line[0] == '#') {
      continue;
    }

    std::istringstream row(line);
    SpectrumEntry entry;
    std::string scale_text;
    if (!std::getline(row, entry.path, '\t') ||
        !std::getline(row, entry.label, '\t') ||
        !std::getline(row, scale_text, '\t')) {
      throw std::runtime_error("Manifest row " +
                               std::to_string(line_number) +
                               " must have three tab-separated fields");
    }
    entry.path = Trim(entry.path);
    entry.label = Trim(entry.label);
    scale_text = Trim(scale_text);
    try {
      entry.scale = std::stod(scale_text);
    } catch (const std::exception&) {
      throw std::runtime_error("Invalid scale factor on manifest row " +
                               std::to_string(line_number));
    }
    if (!std::isfinite(entry.scale) || entry.scale <= 0.0) {
      throw std::runtime_error("Scale factor must be positive on manifest row " +
                               std::to_string(line_number));
    }
    if (!IsAbsolutePath(entry.path)) {
      entry.path = base + "/" + entry.path;
    }
    entries.push_back(entry);
  }

  if (entries.empty()) {
    throw std::runtime_error("Spectrum manifest contains no entries: " +
                             manifest_path);
  }
  return entries;
}

inline TGraph* MakeGraph(const Spectrum& spectrum, double scale = 1.0) {
  TGraph* graph = new TGraph(static_cast<int>(spectrum.energy.size()));
  for (std::size_t index = 0; index < spectrum.energy.size(); ++index) {
    graph->SetPoint(static_cast<int>(index), spectrum.energy[index],
                    scale * spectrum.value[index]);
  }
  return graph;
}

inline void EnsureOutputDirectory(const std::string& output_path) {
  const std::string directory = ParentDirectory(output_path);
  if (directory != "." && gSystem->mkdir(directory.c_str(), true) != 0 &&
      gSystem->AccessPathName(directory.c_str())) {
    throw std::runtime_error("Cannot create output directory: " + directory);
  }
}

}  // namespace cshine_src

#endif

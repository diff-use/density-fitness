//
// Created by Marcus Collins on 1/15/26.
//


#include <filesystem>
#include <fstream>
#include <iomanip>

#include <cif++/gzio.hpp>
#include "pybind11_json/pybind11_json.hpp"
#include <nlohmann/json.hpp>

#include <pdb-redo/BondMap.hpp>
#include <pdb-redo/Compound.hpp>
#include <pdb-redo/Statistics.hpp>

#include "density-methods.h"

#include "pybind11/pybind11.h"

namespace fs = std::filesystem;
namespace py = pybind11;
namespace nl = nlohmann;
using namespace pybind11::literals;

nl::json _compute_stats_from_difference_maps(
	std::string const &structure_file_path,
	std::string const &difference_map_file_path,
	std::string const &fo_map_file_path,
	float reshi,
	float reslo)
{
	cif::gzio::ifstream xyzinFile(structure_file_path);
	if (not xyzinFile.is_open())
		throw std::runtime_error("Could not open xyzin file");

	cif::file structure_file = cif::pdb::read(xyzinFile);
	cif::mm::structure structure(structure_file, 1, cif::mm::structure_open_options{ .skip_hydrogen = true });

	pdb_redo::MapMaker<float> mm;

	load_difference_maps(reshi, reslo, fo_map_file_path, difference_map_file_path, structure_file, mm);

	pdb_redo::EDIAStatsCollector collector(mm, structure, false);
	std::vector<pdb_redo::ResidueStatistics> r = collector.collect();

	nl::json stats;
	create_residue_stats(structure, r, stats);
	return stats;
}


void output_stats_from_difference_maps(
	std::string const &structure_file_path,
	std::string const &difference_map_file_path,
	std::string const &fo_map_file_path,
	std::string const &output_file_path,
	float reshi,
	float reslo)
{
	nl::json stats = _compute_stats_from_difference_maps(structure_file_path, difference_map_file_path, fo_map_file_path, reshi, reslo);

	std::ofstream outFile(output_file_path);
	outFile << stats << std::endl;
}

py::object compute_stats_from_difference_maps(
	std::string const &structure_file_path,
	std::string const &difference_map_file_path,
	std::string const &fo_map_file_path,
	float reshi,
	float reslo)
{
	nl::json stats = _compute_stats_from_difference_maps(structure_file_path, difference_map_file_path, fo_map_file_path, reshi, reslo);
    py::object pystats = stats;
	return pystats;
}

PYBIND11_MODULE(py_density_fitness, m)
{
	m.doc() = "Density fitness module for computing statistics about electron density support for structures";
	m.def("output_stats_from_difference_maps", &output_stats_from_difference_maps, "Output statistics from CCP4 difference maps");
	m.def("compute_stats_from_difference_maps",
		&compute_stats_from_difference_maps,
		R"pbdoc(Return a list of dictionaries containing statistics from CCP4 difference maps
        Parameters
        ----------
        structure_file_path: str
            path to the .cif or .pdb file containing coordinates to use for the calculations.
        difference_map_file_path: str
            path to a CCP4 2Fo-Fc map file.
        fo_map_file_path: str
			path to a CCP4 Fo-Fc map file.
		reshi: float
            The high resolution limit. If set to 0.0, will attempt to find limit from the map files
        reslo: float
            The low resolution limit. If set to 0.0, will attempt to find limit from the map files

        Returns
        -------
        list[dict[str, Any]]
            Various statistics for each residue in the .cif file.)pbdoc",
	    py::arg("structure_file_path"), py::arg("difference_map_file_path"),
		py::arg("fo_map_file_path"), py::arg("reshi"), py::arg("reslo")
	);
}
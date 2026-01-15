//
// Created by Marcus Collins on 1/15/26.
//

#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>
#include <pdb-redo/MapMaker.hpp>
#include <pdb-redo/Statistics.hpp>

namespace fs = std::filesystem;

void recalculate_or_load_map(
	fs::path &hklin,
	std::string &aniso_scaling,
	float samplingRate,
	bool electronScattering,
	bool no_bulk,
	bool recalc,
	cif::mm::structure &structure,
	pdb_redo::MapMaker<float> &mm);

void load_difference_maps(
	float reshi,
	float reslo,
	std::string const &fo_map_file,
	std::string const &df_map_file,
	cif::file &structure_file,
	pdb_redo::MapMaker<float> &mm);

void create_residue_stats(
	cif::mm::structure &structure,
	std::vector<pdb_redo::ResidueStatistics> const &r,
	nlohmann::json &stats);
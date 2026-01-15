//
// Created by Marcus Collins on 1/15/26.
//

#include "density-methods.h"

#include <cif++/gzio.hpp>
#include <pdb-redo/Compound.hpp>

void recalculate_or_load_map(
	fs::path &hklin,
	std::string &aniso_scaling,
	float samplingRate,
	bool electronScattering,
	bool no_bulk,
	bool recalc,
	cif::mm::structure &structure,
	pdb_redo::MapMaker<float> &mm)
{
	if (recalc)
	{
		auto aniso_type = pdb_redo::MapMaker<float>::as_None;
		if (not aniso_scaling.empty())
		{
			if (aniso_scaling == "observed")
				aniso_type = pdb_redo::MapMaker<float>::as_Observed;
			else if (aniso_scaling == "calculated")
				aniso_type = pdb_redo::MapMaker<float>::as_Calculated;
		}

		mm.calculate(
			hklin, structure, no_bulk, aniso_type, samplingRate, electronScattering);
	}
	else
		mm.loadMTZ(hklin, samplingRate);
}

void load_difference_maps(float reshi, float reslo, std::string const &fo_map_file, std::string const &df_map_file, cif::file &structure_file, pdb_redo::MapMaker<float> &mm)
{
	using namespace cif::literals;

	auto &db = structure_file.front();
	auto entry_id = db["entry"].empty() ? db.name() : db["entry"].front().get<std::string>("id");

	auto f = db["reflns"].find1("entry_id"_key == entry_id);

	if (reshi == 0.0 & not f["d_resolution_high"].empty())
		reshi = f["d_resolution_high"].as<float>();
	if (reshi == 0.0)
		throw std::runtime_error("missing high resolution");

	if (reslo == 0.0 & not f["d_resolution_low"].empty())
		reslo = f["d_resolution_low"].as<float>();
	if (reslo == 0.0)
		throw std::runtime_error("missing low resolution");

	mm.loadMaps(df_map_file, fo_map_file, reshi, reslo);
}

void create_residue_stats(cif::mm::structure &structure, std::vector<pdb_redo::ResidueStatistics> const &r, nlohmann::json &stats)
{
	using object = nlohmann::json;

	for (auto i : r)
	{
		auto &res = structure.get_residue(i.asymID, i.seqID, i.authSeqID);

		stats.emplace_back(object{
			{ "asymID", i.asymID },
			{ "seqID", i.seqID },
			{ "compID", i.compID },
			{ "pdb", { { "strandID", res.get_pdb_strand_id() },
						 { "seqNum", i.authSeqID.empty() ? 0 : stoi(i.authSeqID) },
						 { "compID", i.compID },
						 { "insCode", res.get_pdb_ins_code() } } },
			{ "RSR", i.RSR },
			{ "SRSR", i.SRSR },
			{ "RSCCS", i.RSCCS },
			{ "NGRID", i.ngrid },
			{ "EDIAm", i.EDIAm },
			{ "OPIA", i.OPIA } });
	}
}
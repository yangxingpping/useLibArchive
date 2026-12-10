#pragma once

#include <iguana/iguana.hpp>
#include <filesystem>
#include <string>
#include <vector>

using std::string;
using std::vector;
namespace fs = std::filesystem;

struct Ax3Dir
{
	double x;
	double y;
	double z;
};
YLT_REFL(Ax3Dir, x, y, z);

struct Ax3Point
{
	double x;
	double y;
	double z;
};
YLT_REFL(Ax3Point, x, y, z);

struct Ax3
{
	Ax3Point origin;
	Ax3Dir xdir;
	Ax3Dir zdir;
};
YLT_REFL(Ax3, origin, xdir, zdir);


struct OneToolMetaData
{
	string toolStp;
	string oToolStp;
	vector<string> chipStls;
	vector<string> oChipStls;
	vector<Ax3> machineDirs;
	string outDir{ "toolPath" };
};
YLT_REFL(OneToolMetaData, toolStp, chipStls, machineDirs, outDir);

struct MetaData
{
	uint32_t major{ 0 };
	uint32_t minor{ 1 };
	uint32_t revnum{ 1 };
	vector<OneToolMetaData> tools;
	string metafileName_{ "meta.json" };
};
YLT_REFL(MetaData, major, minor, revnum, tools, metafileName_);

class ProjectArchive
{
public:
	ProjectArchive(MetaData meta, string output);

	void createArchive(const fs::path& sourceDirectory, const fs::path& archivePath);
	void createArchive();
	vector<string> listArchive(const fs::path& archivePath);
	vector<char> readArchiveFile(const fs::path& archivePath, const string& entryPath);

private:
	MetaData meta_;
	string output_;
};

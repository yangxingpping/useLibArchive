#pragma once

#include <iguana/iguana.hpp>
#include <string>
#include <vector>

using std::string;
using std::vector;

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
	vector<string> chipStls;
	vector<Ax3> machineDirs;
	string outDir{ "toolPath" };
};
YLT_REFL(OneToolMetaData, toolStp, chipStls, machineDirs);

struct MetaData
{
	uint32_t major{ 0 };
	uint32_t minor{ 1 };
	uint32_t revnum{ 1 };
	vector<OneToolMetaData> tools;
};
YLT_REFL(MetaData, major, minor, revnum, tools);

class ProjectArchive
{
public:

private:
	MetaData meta_;
};

#include "spdlog/spdlog.h"
#include <nameof.hpp>

#include <archive.h>
#include <archive_entry.h>
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "ErrorCode.h"
#include "ProjectArchive.h"

namespace fs = std::filesystem;

int add(int a, int b)
{
	return a + b;
}

namespace
{
void checkArchiveResult(struct archive* archive, int result, const char* operation)
{
	if (result < ARCHIVE_WARN)
	{
		throw std::runtime_error(std::string(operation) + ": " + archive_error_string(archive));
	}
}
}

int main(void)
{
	int bbb{ 11 };
	auto afunc = NAMEOF_FULL(add);
	auto avar = NAMEOF(bbb);
	spdlog::info("hello,world");

	MetaData metadata;
	OneToolMetaData td;
	
	td.chipStls = { "stl1.stl", "stl2.stl" };
	td.toolStp = "stp1.stp";
	td.oToolStp = "x64/Debug/archive.dll";
	td.oChipStls = { "x64/Release/fmt.dll", "x64/Release/Project73.pdb" };
	metadata.tools.push_back(td);

	ProjectArchive mm(metadata, "output.tar.gz");
	mm.createArchive();

	// 示例：取消注释并替换为实际目录和压缩包路径后调用。
	/*ProjectArchive projectArchive;
	projectArchive.createArchive("x64/", "output.tar.gz");
	for (const auto& item : projectArchive.listArchive("output.tar.gz"))
	{
		spdlog::info("{}", item);
	}
	const auto data = projectArchive.readArchiveFile("output.tar.gz", "Debug/archive.dll");*/
	//std::cout.write(data.data(), static_cast<std::streamsize>(data.size()));

	return 0;
}


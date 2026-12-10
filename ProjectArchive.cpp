#include "ProjectArchive.h"

#include <archive.h>
#include <archive_entry.h>

#include <array>
#include <fstream>
#include <stdexcept>
#include <exception>
#include <iguana/iguana.hpp>
#include <sstream>
#include <cstring>

using std::runtime_error;

namespace
{
	void checkArchiveResult(struct archive* archive, int result, const char* operation)
	{
		if (result < ARCHIVE_WARN)
		{
			throw runtime_error(string(operation) + ": " + archive_error_string(archive));
		}
	}

	void archiveFileContext(struct archive* archive, string& archivefilename, string& context)
	{
		struct archive_entry* entry = archive_entry_new();
		if (!entry)
		{
			throw runtime_error("archive_entry_new failed for metadata");
		}
		archive_entry_set_pathname(entry, archivefilename.c_str());
		archive_entry_set_filetype(entry, AE_IFREG);
		archive_entry_set_perm(entry, 0644);
		archive_entry_set_size(entry, static_cast<la_int64_t>(context.size()));
		try
		{
			checkArchiveResult(archive, archive_write_header(archive, entry), "write metadata header");
			const la_ssize_t written = archive_write_data(archive, context.data(), context.size());
			if (written < 0 || static_cast<size_t>(written) != context.size())
			{
				throw runtime_error(std::string("write metadata data: ") + archive_error_string(archive));
			}
		}
		catch (...)
		{
			archive_entry_free(entry);
			throw;
		}
		archive_entry_free(entry);
	}

	void archiveMetaFile(struct archive* archive, MetaData& metaData)
	{
		std::string json;
		iguana::to_json(metaData, json);

		struct archive_entry* entry = archive_entry_new();
		if (!entry)
		{
			throw runtime_error("archive_entry_new failed for metadata");
		}
		archive_entry_set_pathname(entry, metaData.metafileName_.c_str());
		archive_entry_set_filetype(entry, AE_IFREG);
		archive_entry_set_perm(entry, 0644);
		archive_entry_set_size(entry, static_cast<la_int64_t>(json.size()));
		try
		{
			checkArchiveResult(archive, archive_write_header(archive, entry), "write metadata header");
			const la_ssize_t written = archive_write_data(archive, json.data(), json.size());
			if (written < 0 || static_cast<size_t>(written) != json.size())
			{
				throw runtime_error(std::string("write metadata data: ") + archive_error_string(archive));
			}
		}
		catch (...)
		{
			archive_entry_free(entry);
			throw;
		}
		archive_entry_free(entry);
	}


}
// 创建 gzip 压缩的 tar 包，将 sourceDirectory 下的普通文件写入 archivePath。
ProjectArchive::ProjectArchive(MetaData meta, string output)
	: meta_(std::move(meta)), output_(std::move(output))
{
}

void ProjectArchive::createArchive(const fs::path& sourceDirectory, const fs::path& archivePath)
{
	if (!fs::is_directory(sourceDirectory))
	{
		throw std::invalid_argument("sourceDirectory must be a directory");
	}

	struct archive* writer = archive_write_new();
	if (!writer)
	{
		throw std::runtime_error("archive_write_new failed");
	}
	try
	{
		checkArchiveResult(writer, archive_write_set_format_pax_restricted(writer), "set tar format");
		checkArchiveResult(writer, archive_write_add_filter_gzip(writer), "enable gzip filter");
		checkArchiveResult(writer, archive_write_open_filename(writer, archivePath.string().c_str()), "open archive");

		for (const auto& item : fs::recursive_directory_iterator(sourceDirectory))
		{
			if (!item.is_regular_file() || item.path() == archivePath)
			{
				continue;
			}

			const fs::path relativePath = fs::relative(item.path(), sourceDirectory);
			std::ifstream input(item.path(), std::ios::binary);
			if (!input)
			{
				throw std::runtime_error("cannot open input file: " + item.path().string());
			}

			struct archive_entry* entry = archive_entry_new();
			if (!entry)
			{
				throw std::runtime_error("archive_entry_new failed");
			}
			archive_entry_set_pathname(entry, relativePath.generic_string().c_str());
			archive_entry_set_filetype(entry, AE_IFREG);
			// archive_entry_set_perm expects permission bits; convert filesystem permissions
			// explicitly without relying on POSIX-only mode_t (not defined by MSVC).
			const auto permissions = static_cast<unsigned int>(fs::status(item.path()).permissions());
			archive_entry_set_perm(entry, static_cast<int>(permissions & 0777u));
			archive_entry_set_size(entry, static_cast<la_int64_t>(fs::file_size(item.path())));
			checkArchiveResult(writer, archive_write_header(writer, entry), "write archive header");

			std::array<char, 64 * 1024> buffer{};
			while (input)
			{
				input.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
				const auto bytesRead = input.gcount();
				if (bytesRead > 0 && archive_write_data(writer, buffer.data(), static_cast<size_t>(bytesRead)) < 0)
				{
					archive_entry_free(entry);
					throw std::runtime_error(std::string("write archive data: ") + archive_error_string(writer));
				}
			}
			archive_entry_free(entry);
		}
		checkArchiveResult(writer, archive_write_close(writer), "close archive");
	}
	catch (...)
	{
		archive_write_free(writer);
		throw;
	}
	archive_write_free(writer);
}

void ProjectArchive::createArchive()
{
	

	struct archive* writer = archive_write_new();
	if (!writer)
	{
		throw std::runtime_error("archive_write_new failed");
	}
	try
	{
		//checkArchiveResult(writer, archive_write_set_format_pax_restricted(writer), "set tar format");
		//checkArchiveResult(writer, archive_write_add_filter_gzip(writer), "enable gzip filter");
		//checkArchiveResult(writer, archive_write_open_filename(writer, archivePath.string().c_str()), "open archive");

		//for (const auto& item : fs::recursive_directory_iterator(sourceDirectory))
		//{
		//	if (!item.is_regular_file() || item.path() == archivePath)
		//	{
		//		continue;
		//	}

		//	const fs::path relativePath = fs::relative(item.path(), sourceDirectory);
		//	std::ifstream input(item.path(), std::ios::binary);
		//	if (!input)
		//	{
		//		throw std::runtime_error("cannot open input file: " + item.path().string());
		//	}

		//	struct archive_entry* entry = archive_entry_new();
		//	if (!entry)
		//	{
		//		throw std::runtime_error("archive_entry_new failed");
		//	}
		//	archive_entry_set_pathname(entry, relativePath.generic_string().c_str());
		//	archive_entry_set_filetype(entry, AE_IFREG);
		//	// archive_entry_set_perm expects permission bits; convert filesystem permissions
		//	// explicitly without relying on POSIX-only mode_t (not defined by MSVC).
		//	const auto permissions = static_cast<unsigned int>(fs::status(item.path()).permissions());
		//	archive_entry_set_perm(entry, static_cast<int>(permissions & 0777u));
		//	archive_entry_set_size(entry, static_cast<la_int64_t>(fs::file_size(item.path())));
		//	checkArchiveResult(writer, archive_write_header(writer, entry), "write archive header");

		//	std::array<char, 64 * 1024> buffer{};
		//	while (input)
		//	{
		//		input.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
		//		const auto bytesRead = input.gcount();
		//		if (bytesRead > 0 && archive_write_data(writer, buffer.data(), static_cast<size_t>(bytesRead)) < 0)
		//		{
		//			archive_entry_free(entry);
		//			throw std::runtime_error(std::string("write archive data: ") + archive_error_string(writer));
		//		}
		//	}
		//	archive_entry_free(entry);
		//}
		//checkArchiveResult(writer, archive_write_close(writer), "close archive");
	}
	catch (...)
	{
		archive_write_free(writer);
		throw;
	}
	archive_write_free(writer);
}

// 列出压缩包内的条目路径及大小。
vector<string> ProjectArchive::listArchive(const fs::path& archivePath)
{
	struct archive* reader = archive_read_new();
	if (!reader)
	{
		throw runtime_error("archive_read_new failed");
	}
	vector<string> entries;
	try
	{
		checkArchiveResult(reader, archive_read_support_filter_all(reader), "enable archive filters");
		checkArchiveResult(reader, archive_read_support_format_all(reader), "enable archive formats");
		checkArchiveResult(reader, archive_read_open_filename(reader, archivePath.string().c_str(), 10240), "open archive");

		struct archive_entry* entry = nullptr;
		int result = ARCHIVE_OK;
		while ((result = archive_read_next_header(reader, &entry)) == ARCHIVE_OK)
		{
			entries.push_back(std::string(archive_entry_pathname(entry)) + " (" +
				std::to_string(archive_entry_size(entry)) + " bytes)");
			archive_read_data_skip(reader);
		}
		if (result != ARCHIVE_EOF)
		{
			checkArchiveResult(reader, result, "read archive entry");
		}
		checkArchiveResult(reader, archive_read_close(reader), "close archive");
	}
	catch (...)
	{
		archive_read_free(reader);
		throw;
	}
	archive_read_free(reader);
	return entries;
}

vector<char> ProjectArchive::readArchiveFile(const fs::path& archivePath, const std::string& entryPath)
{
	struct archive* reader = archive_read_new();
	if (!reader)
	{
		throw std::runtime_error("archive_read_new failed");
	}
	std::vector<char> contents;
	try
	{
		checkArchiveResult(reader, archive_read_support_filter_all(reader), "enable archive filters");
		checkArchiveResult(reader, archive_read_support_format_all(reader), "enable archive formats");
		checkArchiveResult(reader, archive_read_open_filename(reader, archivePath.string().c_str(), 10240), "open archive");

		struct archive_entry* entry = nullptr;
		int result = ARCHIVE_OK;
		bool found = false;
		std::array<char, 64 * 1024> buffer{};
		while ((result = archive_read_next_header(reader, &entry)) == ARCHIVE_OK)
		{
			if (entryPath == archive_entry_pathname(entry))
			{
				found = true;
				la_ssize_t bytesRead = 0;
				while ((bytesRead = archive_read_data(reader, buffer.data(), buffer.size())) > 0)
				{
					contents.insert(contents.end(), buffer.data(), buffer.data() + bytesRead);
				}
				if (bytesRead < 0)
				{
					checkArchiveResult(reader, ARCHIVE_FATAL, "read archive file data");
				}
				break;
			}
			archive_read_data_skip(reader);
		}
		if (!found)
		{
			if (result != ARCHIVE_EOF)
			{
				checkArchiveResult(reader, result, "search archive entry");
			}
			throw std::runtime_error("archive entry not found: " + entryPath);
		}
		checkArchiveResult(reader, archive_read_close(reader), "close archive");
	}
	catch (...)
	{
		archive_read_free(reader);
		throw;
	}
	archive_read_free(reader);
	return contents;
}



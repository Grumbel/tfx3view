// tfxdat — list / extract members from DID TFX .dat archives (EF2000, ADF, TAW).
//
// Filenames are stored only as hashes in the archive. Named extraction requires
// knowing the original path (e.g. "3\\efa.3"). "dump" writes every entry as
// hash_XXXXXXXX.bin for offline inspection. "lookup" tests a path dictionary
// against the archive (reverse lookup by trying known names).

#include "../framework/framework.hpp"
#include "../framework/Text.hpp"
#include "../framework/output streams.hpp"
#include "../framework/posix/StandardOutputStream.hpp"
#include "../framework/platform.hpp"
#include "../libTFX/libTFX.hpp"
#include "../libTFX/TAW DAT.hpp"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>

POSIX::StandardOutputStream stdOut(false);
POSIX::StandardOutputStream stdErr(true);
ASCIIStreamWriter out(stdOut);
ASCIIStreamWriter errors(stdErr);

namespace {

	void usage() {
		std::fprintf(stderr,
			"Usage:\n"
			"  tfxdat list   <archive.dat>\n"
			"  tfxdat dump   <archive.dat> -o <outdir>\n"
			"  tfxdat lookup <archive.dat> <path> [path...]\n"
			"  tfxdat lookup <archive.dat> --paths <listfile>\n"
			"  tfxdat extract  <archive.dat> -o <outdir> <path> [path...]\n"
			"  tfxdat extract  <archive.dat> -o <outdir> --paths <listfile>\n"
			"  tfxdat textures <archive.dat> -o <outdir> [init-path...]\n"
			"\n"
			"Paths use game syntax with backslashes, e.g. 3\\\\efa.3 or 3/efa.3\n"
			"(slashes are accepted and converted).\n"
			"\n"
			"list     — archive version, directory/extension tables, entry count\n"
			"dump     — write every member as hash_XXXXXXXX.bin (names unknown)\n"
			"lookup   — test which known paths exist (dictionary reverse lookup)\n"
			"extract  — pull known paths by hash lookup\n"
			"textures — parse 3\\init3d.txt / red*.ini and extract referenced .tm/.raw\n"
			"\n"
			"Path dictionaries under tools/:\n"
			"  ef2000-support.paths  palettes + 3\\init3d.txt\n"
			"  ef2000-shapes.paths   common aircraft / effect shapes\n"
			"  taw-support.paths     TAW/ADF red*.ini + *pal.col\n"
		);
	}

	bool mkdir_p(std::string path) {
		if (path.empty() || path == ".") return true;
		for (size_t i = 1; i < path.size(); ++i) {
			if (path[i] == '/') {
				path[i] = '\0';
				if (::mkdir(path.c_str(), 0755) != 0 && errno != EEXIST) {
					path[i] = '/';
					return false;
				}
				path[i] = '/';
			}
		}
		if (::mkdir(path.c_str(), 0755) != 0 && errno != EEXIST) return false;
		return true;
	}

	std::string parentDir(std::string const & path) {
		auto pos = path.find_last_of('/');
		if (pos == std::string::npos) return ".";
		if (pos == 0) return "/";
		return path.substr(0, pos);
	}

	// Game paths use '\\'; normalise to lower-case with backslashes for DAT lookup.
	std::string toGamePath(char const * s) {
		std::string r;
		for (; *s; ++s) {
			char c = *s;
			if (c == '/') c = '\\';
			if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
			// Collapse runs of backslashes (shell '3\\\\name.3' → 3\\name.3)
			if (c == '\\' && !r.empty() && r.back() == '\\') continue;
			r.push_back(c);
		}
		// Bare "foo.3" → try under 3\\ (EF2000 shapes live there)
		if (r.find('\\') == std::string::npos) {
			auto dot = r.find_last_of('.');
			if (dot != std::string::npos && r.substr(dot) == ".3") {
				r = "3\\" + r;
			}
		}
		return r;
	}

	// Filesystem path: backslash → slash, keep case as given for display names.
	std::string toFsPath(std::string gamePath) {
		for (char & c : gamePath) {
			if (c == '\\') c = '/';
		}
		return gamePath;
	}

	bool writeFile(std::string const & fsPath, Range<Byte const> const & data) {
		if (!mkdir_p(parentDir(fsPath))) {
			std::fprintf(stderr, "mkdir failed: %s\n", parentDir(fsPath).c_str());
			return false;
		}
		FILE * f = std::fopen(fsPath.c_str(), "wb");
		if (!f) {
			std::fprintf(stderr, "open failed: %s\n", fsPath.c_str());
			return false;
		}
		Size const n = sizeOf(data);
		if (n && std::fwrite(data.toBeginning, 1, n, f) != n) {
			std::fprintf(stderr, "write failed: %s\n", fsPath.c_str());
			std::fclose(f);
			return false;
		}
		std::fclose(f);
		return true;
	}

	char const * versionName(libTFX::TFXVersion v) {
		using libTFX::TFXVersion;
		switch (v) {
		case TFXVersion::tfx:      return "TFX";
		case TFXVersion::inferno:  return "Inferno";
		case TFXVersion::ef2000:   return "EF2000";
		case TFXVersion::ef2000v2: return "EF2000 v2 / Super EF2000";
		case TFXVersion::adf:      return "F-22 ADF";
		case TFXVersion::taw:      return "F-22 Total Air War";
		default:                   return "unknown";
		}
	}

	int cmdList(char const * archive) {
		libTFX::TAW::DATFile dat(archive);
		out << "version: " << versionName(dat.tfxVersion()) << "\n";
		out << "files:   " << dat.numberOfFiles() << "\n";
		out << "directories (" << dat.numberOfDirectoryNames() << "):\n";
		for (Number i = 0; i < dat.numberOfDirectoryNames(); ++i) {
			out << "  " << dat.directoryNameAt(i) << "\\\n";
		}
		out << "extensions (" << dat.numberOfFileExtensions() << "):\n";
		for (Number i = 0; i < dat.numberOfFileExtensions(); ++i) {
			out << "  " << dat.fileExtensionAt(i) << "\n";
		}
		return 0;
	}

	int cmdDump(char const * archive, char const * outdir) {
		libTFX::TAW::DATFile dat(archive);
		if (!mkdir_p(outdir)) {
			std::fprintf(stderr, "cannot create %s\n", outdir);
			return 1;
		}
		Number ok = 0;
		for (Number i = 0; i < dat.numberOfFiles(); ++i) {
			auto const hash = dat.hashAt(i);
			auto const data = dat.fileAt(i);
			char name[64];
			std::snprintf(name, sizeof name, "%s/hash_%08x.bin", outdir, unsigned(hash));
			if (writeFile(name, data)) {
				++ok;
			}
		}
		out << "wrote " << ok << " / " << dat.numberOfFiles() << " files to " << outdir << "\n";
		return ok == dat.numberOfFiles() ? 0 : 1;
	}

	int cmdExtract(char const * archive, char const * outdir, std::vector<std::string> const & paths) {
		libTFX::TAW::DATFile dat(archive);
		if (!mkdir_p(outdir)) {
			std::fprintf(stderr, "cannot create %s\n", outdir);
			return 1;
		}
		Number ok = 0, fail = 0;
		for (auto const & raw : paths) {
			std::string game = toGamePath(raw.c_str());
			try {
				auto const data = dat[Text::range(game.c_str())];
				std::string fs = std::string(outdir) + "/" + toFsPath(game);
				if (writeFile(fs, data)) {
					out << "ok  " << game.c_str() << " (" << sizeOf(data) << " bytes)\n";
					++ok;
				} else {
					++fail;
				}
			} catch (...) {
				out << "miss " << game.c_str() << "\n";
				++fail;
			}
		}
		out << "extracted " << ok << ", failed " << fail << "\n";
		return fail ? 1 : 0;
	}

	
	// Test which dictionary paths resolve in the archive (hash reverse via known names).
	int cmdLookup(char const * archive, std::vector<std::string> const & paths) {
		libTFX::TAW::DATFile dat(archive);
		Number ok = 0, fail = 0;
		for (auto const & raw : paths) {
			std::string game = toGamePath(raw.c_str());
			try {
				auto const data = dat[Text::range(game.c_str())];
				out << "ok   " << game.c_str() << "  " << sizeOf(data) << " bytes\n";
				++ok;
			} catch (...) {
				out << "miss " << game.c_str() << "\n";
				++fail;
			}
		}
		out << "found " << ok << ", missing " << fail << " / " << (ok + fail) << "\n";
		return fail == 0 ? 0 : 1;
	}


	// Lower-case ASCII in place (INI section/property names are case-insensitive).
	void toLowerAscii(std::string & s) {
		for (char & c : s) {
			if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
		}
	}

	// Parse a TFX 3D table (init3d.txt / red*.ini) for [dir] tm= and [globaltextures] slots.
	// Returns game paths for .tm (indices 0..100) and agp\*.raw (indices > 100).
	// Does not load texel data — only path strings for archive lookup.
	std::vector<std::string> texturePathsFrom3DTable(Range<ASCIICharacter const> text) {
		std::vector<std::string> paths;
		std::string section;
		std::string tmDir; // e.g. "red1400" or "tm"

		auto skipWs = [&](ASCIICharacter const *& p, ASCIICharacter const * end) {
			while (p < end && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) ++p;
		};

		ASCIICharacter const * p = text.toBeginning;
		ASCIICharacter const * end = text.toEnd;
		while (p < end) {
			skipWs(p, end);
			if (p >= end) break;

			if (*p == '[') {
				++p;
				ASCIICharacter const * start = p;
				while (p < end && *p != ']' && *p != '\n' && *p != '\r') ++p;
				section.assign(start, p);
				toLowerAscii(section);
				if (p < end && *p == ']') ++p;
				continue;
			}

			// property name
			ASCIICharacter const * nameStart = p;
			while (p < end && *p != '=' && *p != '\n' && *p != '\r' && *p != ' ' && *p != '\t') ++p;
			std::string name(nameStart, p);
			toLowerAscii(name);
			skipWs(p, end);
			if (p >= end || *p != '=') {
				// skip rest of line
				while (p < end && *p != '\n' && *p != '\r') ++p;
				continue;
			}
			++p; // skip '='
			skipWs(p, end);
			ASCIICharacter const * valStart = p;
			while (p < end && *p != '\n' && *p != '\r') ++p;
			// trim trailing space
			ASCIICharacter const * valEnd = p;
			while (valEnd > valStart && (valEnd[-1] == ' ' || valEnd[-1] == '\t')) --valEnd;
			std::string value(valStart, valEnd);
			toLowerAscii(value);

			if (section == "dir" && name == "tm") {
				tmDir = value;
				// ensure trailing backslash is not present
				while (!tmDir.empty() && (tmDir.back() == '\\' || tmDir.back() == '/'))
					tmDir.pop_back();
			} else if (section == "globaltextures" && !value.empty()) {
				// Property name is the slot index (decimal).
				unsigned index = 0;
				bool ok = true;
				for (char c : name) {
					if (c < '0' || c > '9') { ok = false; break; }
					index = index * 10u + unsigned(c - '0');
				}
				if (!ok) continue;
				if (value.size() > 8) value.resize(8);

				std::string gamePath;
				if (index <= 100u) {
					if (tmDir.empty()) {
						// Cannot form path yet; skip (same rule as ThreeDFile).
						continue;
					}
					gamePath = tmDir + "\\" + value + ".tm";
				} else {
					gamePath = std::string("agp\\") + value + ".raw";
				}
				paths.push_back(gamePath);
			}
		}
		return paths;
	}

	// Default 3D table paths tried when the user does not pass any.
	std::vector<std::string> default3DTablePaths(libTFX::TFXVersion version) {
		using libTFX::TFXVersion;
		std::vector<std::string> r;
		if (version == TFXVersion::adf || version == TFXVersion::taw) {
			static char const * const taw[] = {
				"3\\red1200.ini", "3\\red1400.ini", "3\\red0600.ini",
				"3\\red0800.ini", "3\\red1000.ini", "3\\red1600.ini",
				"3\\red1800.ini", "3\\red2000.ini", "3\\redmoon.ini", "3\\rednomo.ini"
			};
			for (auto * s : taw) r.push_back(s);
		} else {
			// EF2000 / Super EF2000 / TFX2: single init3d.txt
			r.push_back("3\\init3d.txt");
		}
		return r;
	}

	int cmdTextures(char const * archive, char const * outdir, std::vector<std::string> const & initPathsIn) {
		libTFX::TAW::DATFile dat(archive);
		if (!mkdir_p(outdir)) {
			std::fprintf(stderr, "cannot create %s\n", outdir);
			return 1;
		}

		std::vector<std::string> initPaths = initPathsIn;
		if (initPaths.empty()) {
			initPaths = default3DTablePaths(dat.tfxVersion());
		}

		Number tablesOk = 0, tablesFail = 0;
		Number texOk = 0, texFail = 0;
		std::vector<std::string> allTexPaths;

		for (auto const & raw : initPaths) {
			std::string game = toGamePath(raw.c_str());
			try {
				auto const data = dat[Text::range(game.c_str())];
				std::string fs = std::string(outdir) + "/" + toFsPath(game);
				if (!writeFile(fs, data)) {
					++tablesFail;
					continue;
				}
				out << "table " << game.c_str() << " (" << sizeOf(data) << " bytes)\n";
				++tablesOk;

				auto texPaths = texturePathsFrom3DTable(reinterpreted<ASCIICharacter const>(data));
				out << "  " << texPaths.size() << " texture path(s) from [globaltextures]\n";
				for (auto const & tp : texPaths) {
					allTexPaths.push_back(tp);
				}
			} catch (...) {
				out << "miss table " << game.c_str() << "\n";
				++tablesFail;
			}
		}

		// Deduplicate while preserving order.
		{
			std::vector<std::string> unique;
			for (auto const & p : allTexPaths) {
				bool seen = false;
				for (auto const & u : unique) {
					if (u == p) { seen = true; break; }
				}
				if (!seen) unique.push_back(p);
			}
			allTexPaths.swap(unique);
		}

		for (auto const & game : allTexPaths) {
			try {
				auto const data = dat[Text::range(game.c_str())];
				std::string fs = std::string(outdir) + "/" + toFsPath(game);
				if (writeFile(fs, data)) {
					out << "ok   " << game.c_str() << " (" << sizeOf(data) << " bytes)\n";
					++texOk;
				} else {
					++texFail;
				}
			} catch (...) {
				out << "miss " << game.c_str() << "\n";
				++texFail;
			}
		}

		// Also pull version-appropriate colour palettes (needed by 3view).
		Number palOk = 0, palFail = 0;
		std::vector<std::string> palettes;
		{
			using libTFX::TFXVersion;
			auto v = dat.tfxVersion();
			if (v == TFXVersion::adf || v == TFXVersion::taw) {
				static char const * const taw[] = {
					"colours\\0600pal.col", "colours\\0800pal.col", "colours\\1000pal.col",
					"colours\\1200pal.col", "colours\\1400pal.col", "colours\\1600pal.col",
					"colours\\1800pal.col", "colours\\2000pal.col", "colours\\moonpal.col",
					"colours\\nomopal.col", "colours\\nvgpal.col"
				};
				for (auto * s : taw) palettes.push_back(s);
			} else {
				static char const * const ef[] = {
					"colours\\pn_cd.col", "colours\\pt_cr.col", "colours\\pt_cd.col",
					"colours\\d_cr1.col", "colours\\d_cr2.col", "colours\\d_cr3.col",
					"colours\\pt_crh.col", "colours\\pn_rn.col", "colours\\pn_cr.col",
					"colours\\p_ev.col"
				};
				for (auto * s : ef) palettes.push_back(s);
			}
		}
		for (auto const & game : palettes) {
			try {
				auto const data = dat[Text::range(game.c_str())];
				std::string fs = std::string(outdir) + "/" + toFsPath(game);
				if (writeFile(fs, data)) {
					out << "pal  " << game.c_str() << " (" << sizeOf(data) << " bytes)\n";
					++palOk;
				} else {
					++palFail;
				}
			} catch (...) {
				out << "miss " << game.c_str() << "\n";
				++palFail;
			}
		}

		out << "tables " << tablesOk << " ok / " << tablesFail << " miss; "
		       "textures " << texOk << " ok / " << texFail << " miss; "
		       "palettes " << palOk << " ok / " << palFail << " miss\n";
		return (tablesOk == 0) ? 1 : 0;
	}

	std::vector<std::string> readPathList(char const * path) {
		std::vector<std::string> r;
		FILE * f = std::fopen(path, "r");
		if (!f) {
			std::fprintf(stderr, "cannot open path list: %s\n", path);
			return r;
		}
		char line[512];
		while (std::fgets(line, sizeof line, f)) {
			char * s = line;
			while (*s == ' ' || *s == '\t') ++s;
			if (*s == '#' || *s == '\0' || *s == '\n' || *s == '\r') continue;
			char * e = s + std::strlen(s);
			while (e > s && (e[-1] == '\n' || e[-1] == '\r' || e[-1] == ' ' || e[-1] == '\t')) --e;
			*e = '\0';
			if (*s) r.push_back(s);
		}
		std::fclose(f);
		return r;
	}

} // namespace

int main(int argc, char ** argv) {
	if (argc < 3) {
		usage();
		return 1;
	}
	char const * cmd = argv[1];
	char const * archive = argv[2];

	try {
		if (0 == std::strcmp(cmd, "list")) {
			return cmdList(archive);
		}
		if (0 == std::strcmp(cmd, "dump")) {
			char const * outdir = nullptr;
			for (int i = 3; i < argc; ++i) {
				if (0 == std::strcmp(argv[i], "-o") && i + 1 < argc) {
					outdir = argv[++i];
				}
			}
			if (!outdir) {
				usage();
				return 1;
			}
			return cmdDump(archive, outdir);
		}
		if (0 == std::strcmp(cmd, "lookup")) {
			char const * listfile = nullptr;
			std::vector<std::string> paths;
			for (int i = 3; i < argc; ++i) {
				if (0 == std::strcmp(argv[i], "--paths") && i + 1 < argc) {
					listfile = argv[++i];
				} else {
					paths.push_back(argv[i]);
				}
			}
			if (listfile) {
				auto more = readPathList(listfile);
				paths.insert(paths.end(), more.begin(), more.end());
			}
			if (paths.empty()) {
				std::fprintf(stderr, "no paths given\n");
				usage();
				return 1;
			}
			return cmdLookup(archive, paths);
		}
		if (0 == std::strcmp(cmd, "extract")) {
			char const * outdir = nullptr;
			char const * listfile = nullptr;
			std::vector<std::string> paths;
			for (int i = 3; i < argc; ++i) {
				if (0 == std::strcmp(argv[i], "-o") && i + 1 < argc) {
					outdir = argv[++i];
				} else if (0 == std::strcmp(argv[i], "--paths") && i + 1 < argc) {
					listfile = argv[++i];
				} else {
					paths.push_back(argv[i]);
				}
			}
			if (!outdir) {
				usage();
				return 1;
			}
			if (listfile) {
				auto more = readPathList(listfile);
				paths.insert(paths.end(), more.begin(), more.end());
			}
			if (paths.empty()) {
				std::fprintf(stderr, "no paths given\n");
				usage();
				return 1;
			}
			return cmdExtract(archive, outdir, paths);
		}
		if (0 == std::strcmp(cmd, "textures")) {
			char const * outdir = nullptr;
			std::vector<std::string> initPaths;
			for (int i = 3; i < argc; ++i) {
				if (0 == std::strcmp(argv[i], "-o") && i + 1 < argc) {
					outdir = argv[++i];
				} else {
					initPaths.push_back(argv[i]);
				}
			}
			if (!outdir) {
				usage();
				return 1;
			}
			return cmdTextures(archive, outdir, initPaths);
		}
		usage();
		return 1;
	} catch (...) {
		errors << "fatal error opening or reading archive\n"
		          "(supported: EF2000 DOS/v2, Super EF2000, F-22 ADF, TAW did.dat)\n";
		return 1;
	}
}

/* main/site_cli.hpp — `voidhormiga-cli site …`: building a website from a
 * terminal (2026-12-22; okf/concepts/website/builder-for-everyone.md).
 *
 * The same verbs Hormiga Pagina's website screen calls (domain/site_build.hpp,
 * app/farm_host.hpp `connect_site`), so an agent and a person build a site one
 * way. Like `farm`, a subcommand of the process with its own session on the
 * same document: the same lock, journal and attribution. */
#pragma once

#include <filesystem>
#include <string>

namespace maiz {
struct HostApp;
}

namespace hormiga {

/* -1 when argv is not a `site` command; otherwise its exit code. */
int site_cli_main(const maiz::HostApp& app, int argc, char** argv, const std::string& given_state,
                  std::filesystem::path& base, std::string& state_name);

} // namespace hormiga

# Wird von skyview via CMAKE_PROJECT_mcp-cpp_INCLUDE beim project(mcp-cpp)-Aufruf des
# MCP-SDK (Neumann-Labs/mcp-cpp, v0.1.0) ausgeführt — CMAKE_CURRENT_SOURCE_DIR
# ist hier das SDK-Quellverzeichnis, damit wirkt die Source-Property im Scope des
# mcp-Targets (set_source_files_properties wirkt nicht über Verzeichnisgrenzen).
#
# Wird gesetzt, wenn skyview mit -DSKYVIEW_MCP_STDIO=OFF konfiguriert wird
# (Default OFF unter Windows/MSVC). stdio_transport.cpp des SDK inkludiert
# POSIX-only-Header (<poll.h>, <unistd.h>, <fcntl.h>) und kompiliert unter MSVC
# nicht (C1083: Cannot open include file 'poll.h'); auf POSIX-Plattformen wird
# die Datei bei SKYVIEW_MCP_STDIO=OFF ebenfalls ausgeschlossen. skyview nutzt dann
# nur den HTTP-Loopback-Transport (src/mcp/McpServer.cpp, Stdio-Block per
# SKYVIEW_MCP_STDIO-Makro ausgeblendet).
set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/src/stdio_transport.cpp"
  PROPERTIES HEADER_FILE_ONLY ON)

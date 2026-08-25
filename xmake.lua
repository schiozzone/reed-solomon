set_project("reed-solomon")
set_xmakever("3.0.0")

set_languages("c++23")
add_rules("mode.debug", "mode.release")

target("reed-solomon")
	set_kind("binary")
	add_files("src/*.cpp")
	add_headerfiles("src/*.hpp")
target_end()

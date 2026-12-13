local source_dirs = {"include", "src", "entry", "tests"}

-- Applies the clang-tidy config
task("lint")
	set_menu({usage = "xmake lint", description = "Run clang-tidy"})
	on_run(function ()
		import("core.project.config")
		import("core.project.project")
		config.load()
		os.exec("xmake project -k compile_commands build")
		local files = {}
		for _, dir in ipairs(source_dirs) do
			-- entry and tests only when enabled
			if (dir ~= "entry" and dir ~= "tests") or config.get(dir) then
				table.join2(files, os.files(path.join(dir, "**.c")), os.files(path.join(dir, "**.cpp")))
			end
		end
		local filter = "--header-filter=(include[/\\\\]" .. project.name() .. "|src)[/\\\\].*"
		os.execv("clang-tidy", table.join({"-p", "build", filter, "--quiet"}, files))
	end)
task_end()

-- Applies the clang-format config
task("fmt")
	set_menu({usage = "xmake fmt [--check]", description = "Run clang-format",
		options = {{"k", "check", "k", nil, "Only check, don't rewrite"}}})
	on_run(function ()
		import("core.base.option")
		local files = {}
		for _, dir in ipairs(source_dirs) do
			for _, ext in ipairs({"c", "cpp", "h", "hpp"}) do
				table.join2(files, os.files(path.join(dir, "**." .. ext)))
			end
		end
		local args = option.get("check") and {"--dry-run", "--Werror"} or {"-i"}
		os.execv("clang-format", table.join(args, files))
	end)
task_end()

-- Runs valgrind
task("memcheck")
	set_menu({usage = "xmake memcheck", description = "Run the tests under valgrind"})
	on_run(function ()
		import("core.project.config")
		import("core.project.project")
		if is_host("windows") then raise("memcheck: Valgrind doesn't run on Windows, use WSL") end
		config.load()
		if not config.get("tests") then raise("memcheck: tests are off, use --tests=y") end
		if config.get("sanitizer") ~= "none" then raise("memcheck: Valgrind can't run sanitized binaries") end
		for _, target in pairs(project.targets()) do
			if target:get("tests") then
				os.execv("xmake", {"build", target:name()})
				os.execv("valgrind", {"--error-exitcode=1", "--leak-check=full", "--errors-for-leak-kinds=definite",
					target:targetfile()})
			end
		end
	end)
task_end()

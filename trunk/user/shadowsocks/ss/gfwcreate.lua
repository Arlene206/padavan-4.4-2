------------------------------------------------
-- This file is part of the luci-app-ssr-plus update.lua
-- By Mattraks
------------------------------------------------
-- match comments/title/whitelist/ip address/excluded_domain
local comment_pattern = "^[!\\[@]+"
local ip_pattern = "^%d+%.%d+%.%d+%.%d+"
local domain_pattern = "([%w%-%_]+%.[%w%.%-%_]+)[%/%*]*"
local excluded_domain = {"apple.com", "sina.cn", "sina.com.cn", "baidu.com", "byr.cn", "jlike.com", "weibo.com", "zhongsou.com", "youdao.com", "sogou.com", "so.com", "soso.com", "aliyun.com", "taobao.com", "jd.com", "qq.com"}
-- gfwlist parameter
local mydnsip = '127.0.0.1'
local mydnsport = '5353'
local ipsetname = 'gfwlist'


-- check excluded domain
local function check_excluded_domain(value)
	for k, v in ipairs(excluded_domain) do
		if value:find(v) then
			return true
		end
	end
end


local function generate_gfwlist()
	local output_path = os.getenv("GFWLIST_OUTPUT") or "/tmp/dnsmasq.dom/gfwlist_list.conf"
	local output_dir = string.match(output_path, "^(.+)/[^/]+$")
	local output_parent = output_dir and string.match(output_dir, "^(.*)/dnsmasq%.dom$")
	if not string.match(output_path, "^/[A-Za-z0-9_./%-]+$") or
		not output_parent or output_parent == "" then
		io.stderr:write("Refusing invalid GFWList output path\n")
		os.exit(1)
	end
	for path_part in string.gmatch(output_path, "[^/]+") do
		if path_part == "." or path_part == ".." then
			io.stderr:write("Refusing GFWList output path traversal\n")
			os.exit(1)
		end
	end
	local dnsmasq_dom_status = os.execute("/sbin/dnsmasq_dom_dir.sh " .. output_parent)
	if dnsmasq_dom_status ~= 0 then
		io.stderr:write("Refusing to write GFWList through an unsafe DNSMasq domain directory\n")
		os.exit(1)
	end

	local domains = {}
	for line in io.lines("/etc/storage/gfwlist/gfwlist_list.conf") do
		if not (string.find(line, comment_pattern) or string.find(line, ip_pattern) or check_excluded_domain(line)) then
			local start, finish, match = string.find(line, domain_pattern)
			if (start) then
				domains[match] = true
			end
		end
	end
	-- Allocate a private sibling stage only after the complete source list was read.
	if next(domains) == nil then
		io.stderr:write("GFWList source contains no valid domains; preserving previous output\\n")
		os.exit(1)
	end

	local stage_pipe = io.popen("/sbin/dnsmasq_dom_dir.sh --stage " .. output_parent, "r")
	if not stage_pipe then
		io.stderr:write("Unable to allocate GFWList staging directory\n")
		os.exit(1)
	end
	local stage_file = stage_pipe:read("*l")
	stage_pipe:close()
	local stage_suffix = "/gfwlist_list.conf"
	local stage_prefix = output_dir .. "/.gfwlist-stage."
	local stage_dir = nil
	if stage_file and string.sub(stage_file, 1, #stage_prefix) == stage_prefix and
		string.sub(stage_file, -#stage_suffix) == stage_suffix then
		stage_dir = string.sub(stage_file, 1, #stage_file - #stage_suffix)
		local stage_identity = string.sub(stage_dir, #stage_prefix + 1)
		if not string.match(stage_identity, "^%d+%.%d+$") then
			stage_dir = nil
		end
	end
	if not stage_dir then
		io.stderr:write("Refusing invalid GFWList staging path\n")
		os.exit(1)
	end

	local out, open_error = io.open(stage_file, "w")
	if not out then
		os.execute("rmdir " .. stage_dir)
		io.stderr:write("Unable to open GFWList staging file: " .. tostring(open_error) .. "\n")
		os.exit(1)
	end
	local function discard_stage()
		os.remove(stage_file)
		os.execute("rmdir " .. stage_dir)
	end

	for k, v in pairs(domains) do
		local write_ok, write_error = out:write(
			string.format("server=/%s/%s#%s\n", k, mydnsip, mydnsport),
			string.format("ipset=/%s/%s\n", k, ipsetname)
		)
		if not write_ok then
			out:close()
			discard_stage()
			io.stderr:write("Unable to write GFWList staging file: " .. tostring(write_error) .. "\n")
			os.exit(1)
		end
	end

	local close_ok, close_error = out:close()
	if not close_ok then
		discard_stage()
		io.stderr:write("Unable to close GFWList staging file: " .. tostring(close_error) .. "\n")
		os.exit(1)
	end
	if os.execute("chmod 644 " .. stage_file) ~= 0 then
		discard_stage()
		io.stderr:write("Unable to set GFWList output permissions\n")
		os.exit(1)
	end
	local rename_ok, rename_error = os.rename(stage_file, output_path)
	if not rename_ok then
		discard_stage()
		io.stderr:write("Unable to publish GFWList output: " .. tostring(rename_error) .. "\n")
		os.exit(1)
	end
	os.execute("rmdir " .. stage_dir)
end

generate_gfwlist()
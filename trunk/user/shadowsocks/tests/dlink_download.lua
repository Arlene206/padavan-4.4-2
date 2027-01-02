local downloader = dofile(arg[1])
local mode = arg[2]
local marker = assert(os.getenv("DLINK_MARKER"))
local args_path = assert(os.getenv("DLINK_CURL_ARGS"))
local function read_file(path)
	local file = assert(io.open(path, "r"))
	local content = file:read("*all")
	file:close()
	return content
end
local function clear_args()
	local file = assert(io.open(args_path, "w"))
	file:close()
end
local function assert_curl_policy(args)
	assert(args:find("--proto\n=http,https\n", 1, true), "curl transfer protocols unrestricted")
	assert(args:find("--proto-redir\n=http,https\n", 1, true), "curl redirect protocols unrestricted")
	assert(args:find("-fsS\n", 1, true), "curl does not fail on HTTP errors")
end
if mode == "failure" then
	local body, ok = downloader.fetch("https://subscription.example.invalid/failure")
	assert(body == nil and ok == false, "curl failure was reported as success")
	local args = read_file(args_path)
	assert_curl_policy(args)
	assert(args:find("https://subscription.example.invalid/failure\n", 1, true), "curl missed URL")
	print("DLink failed-fetch regression: PASS")
	return
end
local payload = "feed'$(touch${IFS}" .. marker .. ")"
local quote_pipe = assert(io.popen("printf '%s' " .. downloader.shell_quote(payload)))
local round_trip = quote_pipe:read("*all")
local quote_ok = quote_pipe:close()
assert(quote_ok and round_trip == payload, "shell quote did not preserve payload")
local marker_file = io.open(marker, "r")
if marker_file then marker_file:close() end
assert(marker_file == nil, "shell metacharacters executed while quoting")
local url = "https://subscription.example.invalid/feed?token='$(touch${IFS}" .. marker .. ")'"
local body, ok = downloader.fetch(url)
assert(ok and body == "subscription fixture", "HTTPS subscription fetch failed")
local args = read_file(args_path)
assert_curl_policy(args)
assert(args:find(url .. "\n", 1, true), "quoted URL was not passed as one arg")
local http_body, http_ok = downloader.fetch("http://legacy.example.invalid/feed")
assert(http_ok and http_body == "subscription fixture", "legacy HTTP subscription rejected")
args = read_file(args_path)
assert_curl_policy(args)
assert(args:find("http://legacy.example.invalid/feed\n", 1, true), "HTTP URL was not passed")
for _, invalid_url in ipairs({
	"ftp://subscription.example.invalid/feed",
	"file:///etc/passwd",
	"https:///missing-host",
	"https://subscription.example.invalid/bad path"
}) do
	clear_args()
	local invalid_body, invalid_ok = downloader.fetch(invalid_url)
	assert(invalid_body == nil and invalid_ok == false, "invalid URL accepted: " .. invalid_url)
	assert(read_file(args_path) == "", "invalid URL reached curl: " .. invalid_url)
end
marker_file = io.open(marker, "r")
if marker_file then marker_file:close() end
assert(marker_file == nil, "subscription URL executed a command")
print("DLink HTTP(S) shell invocation regression: PASS")

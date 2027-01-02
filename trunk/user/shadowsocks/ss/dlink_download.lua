local M = {}
function M.shell_quote(value)
	return "'" .. tostring(value):gsub("'", "'\\''") .. "'"
end
local function is_valid_url(url)
	if type(url) ~= "string" or url == "" or url:find("[%s%z]") then return false end
	local lower_url = url:lower()
	local authority = lower_url:match("^https://([^/%?#]+)") or lower_url:match("^http://([^/%?#]+)")
	return authority ~= nil and authority ~= ""
end
function M.fetch(url)
	if not is_valid_url(url) then return nil, false end
	local command = "curl --proto '=http,https' --proto-redir '=http,https' -fsS --connect-timeout 15 --retry 5 -- " .. M.shell_quote(url)
	local stdout = io.popen(command)
	if not stdout then return nil, false end
	local body = stdout:read("*all") or ""
	local ok = stdout:close()
	if not ok then return nil, false end
	body = body:gsub("^%s*(.-)%s*$", "%1")
	if body == "" then return nil, false end
	return body, true
end
return M

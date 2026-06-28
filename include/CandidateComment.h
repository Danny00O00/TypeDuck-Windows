#pragma once

#include <string>
#include <vector>

namespace weasel {

struct CandidateCommentParts {
	bool is_reverse_lookup = false;
	bool has_romanization = false;
	bool is_rich_payload = false;
	std::wstring display_comment;
	std::wstring romanization;
	std::vector<std::wstring> rich_entries;
};

inline CandidateCommentParts ParseCandidateComment(const std::wstring& comment)
{
	CandidateCommentParts parts;
	if (comment.empty())
		return parts;

	parts.is_reverse_lookup = comment.front() == L'\v';
	const size_t form_feed_start = comment.find(L'\f');
	const size_t escaped_form_feed_start = comment.find(L"\\f");
	size_t payload_start = form_feed_start;
	size_t marker_length = 1;
	if (escaped_form_feed_start != std::wstring::npos &&
		(form_feed_start == std::wstring::npos ||
		 escaped_form_feed_start < form_feed_start)) {
		payload_start = escaped_form_feed_start;
		marker_length = 2;
	}
	const size_t display_start = parts.is_reverse_lookup ? 1 : 0;
	const size_t display_end = payload_start == std::wstring::npos
		? comment.size()
		: payload_start;
	if (display_end > display_start)
		parts.display_comment = comment.substr(display_start, display_end - display_start);

	if (payload_start == std::wstring::npos ||
		payload_start + marker_length >= comment.size())
		return parts;

	parts.has_romanization = true;
	std::wstring payload = comment.substr(payload_start + marker_length);
	if (payload.front() != L'\r') {
		parts.romanization = payload;
		return parts;
	}

	parts.is_rich_payload = true;
	size_t entry_start = 1;
	while (entry_start <= payload.size()) {
		const size_t entry_end = payload.find(L'\r', entry_start);
		std::wstring entry = payload.substr(
			entry_start,
			entry_end == std::wstring::npos ? std::wstring::npos : entry_end - entry_start);
		if (!entry.empty())
			parts.rich_entries.push_back(std::move(entry));
		if (entry_end == std::wstring::npos)
			break;
		entry_start = entry_end + 1;
	}
	return parts;
}

}  // namespace weasel

// TestResponseParser.cpp : Defines the entry point for the console application.
//

#include "stdafx.h"
#include <boost/detail/lightweight_test.hpp>
#include <AsciiModeSync.h>
#include <CandidateComment.h>
#include <ResponseParser.h>
#include <boost/archive/text_woarchive.hpp>
#include <sstream>
#include <string>

void test_1()
{
	WCHAR resp[] = 
		L"action=noop\n"
		;
	DWORD len = wcslen(resp);
	std::wstring commit;
	weasel::Context ctx;
	weasel::Status status;
	weasel::ResponseParser parser(&commit, &ctx, &status);
	parser(resp, len);
	BOOST_TEST(commit.empty());
	BOOST_TEST(ctx.empty());
}

void test_2()
{
	WCHAR resp[] = 
		L"action=commit\n"
		L"commit=教這句話上屏=3.14\n"
		;
	DWORD len = wcslen(resp);
	std::wstring commit;
	weasel::Context ctx;
	weasel::Status status;
	ctx.aux.str = L"從前的值";
	weasel::ResponseParser parser(&commit, &ctx, &status);
	parser(resp, len);
	BOOST_TEST(commit == L"教這句話上屏=3.14");
	BOOST_TEST(ctx.preedit.empty());
	BOOST_TEST(ctx.aux.str == L"從前的值");
	BOOST_TEST(ctx.cinfo.candies.empty());
}

void test_3()
{
	WCHAR resp[] = 
		L"action=ctx\n"
		L"ctx.preedit=寫作串=3.14\n"
		L"ctx.aux=sie'zuoh'chuan=3.14\n"
		;
	DWORD len = wcslen(resp);
	std::wstring commit;
	weasel::Context ctx;
	weasel::Status status;
	weasel::ResponseParser parser(&commit, &ctx, &status);
	parser(resp, len);
	BOOST_TEST(commit.empty());
	BOOST_TEST(ctx.preedit.str == L"寫作串=3.14");
	BOOST_TEST(ctx.preedit.attributes.empty());
	BOOST_TEST(ctx.aux.str == L"sie'zuoh'chuan=3.14");
}

void test_4()
{
	weasel::CandidateInfo expected;
	expected.currentPage = 0;
	expected.totalPages = 1;
	expected.highlighted = 1;
	expected.is_last_page = true;
	expected.candies.push_back(weasel::Text(L"候選甲"));
	expected.candies.push_back(weasel::Text(L"候選乙"));
	expected.comments.push_back(weasel::Text(L" \x262f "));
	expected.comments.push_back(weasel::Text(L"\\fngo5hai6"));
	expected.labels.push_back(weasel::Text(L"1"));
	expected.labels.push_back(weasel::Text(L"2"));

	std::wstringstream serialized;
	{
		boost::archive::text_woarchive archive(serialized);
		archive << expected;
	}
	std::wstring resp =
		L"action=ctx\n"
		L"ctx.preedit=候選乙=3.14\n"
		L"ctx.preedit.cursor=0,3\n"
		L"ctx.cand=" + serialized.str() + L"\n";
	DWORD len = static_cast<DWORD>(resp.length());
	std::wstring commit;
	weasel::Context ctx;
	weasel::Status status;
	weasel::ResponseParser parser(&commit, &ctx, &status);
	parser(&resp[0], len);
	BOOST_TEST(commit.empty());
	BOOST_TEST(ctx.preedit.str == L"候選乙=3.14");
	BOOST_ASSERT(1 == ctx.preedit.attributes.size());
	weasel::TextAttribute attr0 = ctx.preedit.attributes[0];
	BOOST_TEST_EQ(weasel::HIGHLIGHTED, attr0.type);
	BOOST_TEST_EQ(0, attr0.range.start);
	BOOST_TEST_EQ(3, attr0.range.end);
	BOOST_TEST(ctx.aux.empty());
	weasel::CandidateInfo& c = ctx.cinfo;
	BOOST_TEST_EQ(c.candies.size(), 2u);
	BOOST_TEST_EQ(c.comments.size(), 2u);
	BOOST_TEST_EQ(c.labels.size(), 2u);
	if (c.candies.size() == 2 && c.comments.size() == 2 && c.labels.size() == 2) {
		BOOST_TEST(c.candies[0].str == L"候選甲");
		BOOST_TEST(c.candies[1].str == L"候選乙");
		BOOST_TEST(c.comments[0].str == L" \x262f ");
		BOOST_TEST(c.comments[1].str == L"\\fngo5hai6");
		BOOST_TEST(c.labels[0].str == L"1");
		BOOST_TEST(c.labels[1].str == L"2");
	}
	BOOST_TEST_EQ(1, c.highlighted);
	BOOST_TEST_EQ(0, c.currentPage);
	BOOST_TEST_EQ(1, c.totalPages);
	BOOST_TEST(c.is_last_page);
}

void test_ascii_mode_sync()
{
	weasel::AsciiModeSync sync;
	BOOST_TEST(!sync.AddSession(1));
	BOOST_TEST(!sync.AddSession(2));

	std::vector<weasel::AsciiModeSync::SessionId> targets = sync.SetMode(1, true);
	BOOST_TEST(sync.GetMode());
	BOOST_TEST_EQ(targets.size(), 1u);
	if (!targets.empty())
		BOOST_TEST_EQ(targets[0], 2u);

	BOOST_TEST(sync.SetMode(2, true).empty());
	BOOST_TEST(sync.AddSession(3));
	sync.RemoveSession(2);
	targets = sync.SetMode(3, false);
	BOOST_TEST(!sync.GetMode());
	BOOST_TEST_EQ(targets.size(), 1u);
	if (!targets.empty())
		BOOST_TEST_EQ(targets[0], 1u);

	sync.Clear();
	BOOST_TEST(sync.SetMode(0, true).empty());
}

void test_candidate_comments()
{
	weasel::CandidateCommentParts simple = weasel::ParseCandidateComment(L" \x262f ");
	BOOST_TEST(simple.display_comment == L" \x262f ");
	BOOST_TEST(!simple.has_romanization);

	weasel::CandidateCommentParts literal_escape =
		weasel::ParseCandidateComment(L"\\fngo5hai6");
	BOOST_TEST(literal_escape.display_comment.empty());
	BOOST_TEST(literal_escape.has_romanization);
	BOOST_TEST(literal_escape.romanization == L"ngo5hai6");

	weasel::CandidateCommentParts romanization =
		weasel::ParseCandidateComment(L"註釋\fngo5hai6");
	BOOST_TEST(romanization.display_comment == L"註釋");
	BOOST_TEST(romanization.has_romanization);
	BOOST_TEST(!romanization.is_rich_payload);
	BOOST_TEST(romanization.romanization == L"ngo5hai6");

	weasel::CandidateCommentParts rich =
		weasel::ParseCandidateComment(L"\f\r\r1,我,ngo5,,0,,,,,,,,,,,,\r");
	BOOST_TEST(rich.has_romanization);
	BOOST_TEST(rich.is_rich_payload);
	BOOST_TEST_EQ(rich.rich_entries.size(), 1u);
	if (!rich.rich_entries.empty())
		BOOST_TEST(rich.rich_entries[0].front() == L'1');

	weasel::CandidateCommentParts reverse =
		weasel::ParseCandidateComment(L"\v反查\fgaan2");
	BOOST_TEST(reverse.is_reverse_lookup);
	BOOST_TEST(reverse.display_comment == L"反查");
	BOOST_TEST(reverse.romanization == L"gaan2");
}

int _tmain(int argc, _TCHAR* argv[])
{
	const bool run_all = argc == 1;
	const bool run_parser = run_all || !_tcscmp(argv[1], _T("/parser"));
	const bool run_ascii = run_all || !_tcscmp(argv[1], _T("/ascii"));
	const bool run_comments = run_all || !_tcscmp(argv[1], _T("/comments"));

	if (run_parser) {
		test_1();
		test_2();
		test_3();
		test_4();
	}
	if (run_ascii)
		test_ascii_mode_sync();
	if (run_comments)
		test_candidate_comments();

	return boost::report_errors();
}


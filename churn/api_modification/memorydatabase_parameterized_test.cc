#include <gtest/gtest.h>

#include <string>
#include <utility>
#include <vector>

#include "common/network/serverexception.h"
#include "server/database/memorydatabase.h"

class MemoryDatabaseParameterizedTest : public testing::Test {
protected:
    MemoryDatabase database;

    void SetUp() override {
        database.createNewsGroup("Test group");
    }
};

TEST_F(MemoryDatabaseParameterizedTest, DuplicateNewsGroupNameIsRejected) {
    try {
        database.createNewsGroup("Test group");
        FAIL() << "Creating a duplicate group should throw ServerException";
    } catch (const ServerException& error) {
        EXPECT_EQ(error.getCode(), Protocol::ERR_NG_ALREADY_EXISTS);
    }

    const auto groups = database.listNewsGroups();
    ASSERT_EQ(groups.size(), 1u);
    EXPECT_EQ(groups.front().name, "Test group");
}

TEST_F(MemoryDatabaseParameterizedTest, DeletedNewsGroupLeavesOtherGroupsUnchanged) {
    database.createNewsGroup("Another group");
    auto groups = database.listNewsGroups();
    ASSERT_EQ(groups.size(), 2u);
    const int deletedId = groups[0].getId();
    const int remainingId = groups[1].getId();

    EXPECT_EQ(database.deleteNewsGroup(deletedId), 1);

    auto remainingGroups = database.listNewsGroups();
    ASSERT_EQ(remainingGroups.size(), 1u);
    EXPECT_EQ(remainingGroups.front().getId(), remainingId);
    EXPECT_EQ(remainingGroups.front().name, "Another group");
}

TEST_F(MemoryDatabaseParameterizedTest, DeletingMissingNewsGroupIsRejected) {
    auto groups = database.listNewsGroups();
    ASSERT_EQ(groups.size(), 1u);
    const int missingId = groups.front().getId() + 1;

    try {
        database.deleteNewsGroup(missingId);
        FAIL() << "Deleting a missing group should throw ServerException";
    } catch (const ServerException& error) {
        EXPECT_EQ(error.getCode(), Protocol::ERR_NG_DOES_NOT_EXIST);
    }

    EXPECT_EQ(database.listNewsGroups().size(), 1u);
}

TEST_F(MemoryDatabaseParameterizedTest, ListingArticlesInMissingNewsGroupIsRejected) {
    auto groups = database.listNewsGroups();
    ASSERT_EQ(groups.size(), 1u);
    const int missingId = groups.front().getId() + 1;

    try {
        database.listArticlesInNewsGroup(missingId);
        FAIL() << "Listing a missing group's articles should throw ServerException";
    } catch (const ServerException& error) {
        EXPECT_EQ(error.getCode(), Protocol::ERR_NG_DOES_NOT_EXIST);
    }
}

TEST_F(MemoryDatabaseParameterizedTest, CreatingArticleInMissingNewsGroupIsRejected) {
    auto groups = database.listNewsGroups();
    ASSERT_EQ(groups.size(), 1u);
    const int missingId = groups.front().getId() + 1;

    try {
        database.createArticle(missingId, "Title", "Author", "Text");
        FAIL() << "Creating an article in a missing group should throw ServerException";
    } catch (const ServerException& error) {
        EXPECT_EQ(error.getCode(), Protocol::ERR_NG_DOES_NOT_EXIST);
    }
}

TEST_F(MemoryDatabaseParameterizedTest, DeletedArticleLeavesOtherArticlesUnchanged) {
    auto groups = database.listNewsGroups();
    ASSERT_EQ(groups.size(), 1u);
    const int groupId = groups.front().getId();
    database.createArticle(groupId, "First title", "First author", "First text");
    database.createArticle(groupId, "Second title", "Second author", "Second text");
    auto articles = database.listArticlesInNewsGroup(groupId);
    ASSERT_EQ(articles.size(), 2u);
    const int deletedId = articles[0].getId();
    const int remainingId = articles[1].getId();

    EXPECT_EQ(database.deleteArticle(groupId, deletedId), 1);

    auto remainingArticles = database.listArticlesInNewsGroup(groupId);
    ASSERT_EQ(remainingArticles.size(), 1u);
    EXPECT_EQ(remainingArticles.front().getId(), remainingId);
    EXPECT_EQ(remainingArticles.front().getTitle(), "Second title");
    // EXPECT_EQ(remainingArticles.front().getAuthor(), "Second author");
    EXPECT_EQ(remainingArticles.front().getAuthorName(), "Second author");
    EXPECT_EQ(remainingArticles.front().getText(), "Second text");
}

class MemoryDatabaseParameterizedGroupListingTest
    : public testing::TestWithParam<std::vector<std::string>> {
protected:
    MemoryDatabase database;
};

TEST_P(MemoryDatabaseParameterizedGroupListingTest, ListsGroupsInIdOrder) {
    const auto& names = GetParam();
    for (const auto& name : names) {
        database.createNewsGroup(name);
    }

    auto groups = database.listNewsGroups();
    ASSERT_EQ(groups.size(), names.size());
    for (std::size_t index = 0; index < groups.size(); ++index) {
        EXPECT_EQ(groups[index].name, names[index]);
        if (index > 0) {
            EXPECT_LT(groups[index - 1].getId(), groups[index].getId());
        }
    }
}

INSTANTIATE_TEST_SUITE_P(
    GroupListings,
    MemoryDatabaseParameterizedGroupListingTest,
    testing::Values(
        std::vector<std::string>{},
        std::vector<std::string>{"Test group"},
        std::vector<std::string>{"Test group", "Another group"}
    )
);

struct ArticleData {
    std::string title;
    std::string author;
    std::string text;
};

using ArticleList = std::vector<ArticleData>;

class MemoryDatabaseParameterizedArticleListingTest
    : public testing::TestWithParam<ArticleList> {
protected:
    MemoryDatabase database;

    void SetUp() override {
        database.createNewsGroup("Test group");
    }
};

TEST_P(MemoryDatabaseParameterizedArticleListingTest, ArticlesCanBeListedAndRead) {
    auto groups = database.listNewsGroups();
    ASSERT_EQ(groups.size(), 1u);
    const int groupId = groups.front().getId();
    const auto& expectedArticles = GetParam();

    for (const auto& article : expectedArticles) {
        database.createArticle(groupId, article.title, article.author, article.text);
    }

    auto articles = database.listArticlesInNewsGroup(groupId);
    ASSERT_EQ(articles.size(), expectedArticles.size());
    for (std::size_t index = 0; index < articles.size(); ++index) {
        auto& article = articles[index];
        const auto& expected = expectedArticles[index];
        if (index > 0) {
            EXPECT_LT(articles[index - 1].getId(), article.getId());
        }
        EXPECT_EQ(article.getTitle(), expected.title);
        // EXPECT_EQ(article.getAuthor(), expected.author);
        EXPECT_EQ(article.getAuthorName(), expected.author);
        EXPECT_EQ(article.getText(), expected.text);
    }

    for (std::size_t index = 0; index < articles.size(); ++index) {
        const int articleId = articles[index].getId();
        const auto& expected = expectedArticles[index];
        auto& article = database.getArticle(groupId, articleId);
        EXPECT_EQ(article.getId(), articleId);
        EXPECT_EQ(article.getTitle(), expected.title);
        // EXPECT_EQ(article.getAuthor(), expected.author);
        EXPECT_EQ(article.getAuthorName(), expected.author);
        EXPECT_EQ(article.getText(), expected.text);
    }
}

INSTANTIATE_TEST_SUITE_P(
    ArticleListings,
    MemoryDatabaseParameterizedArticleListingTest,
    testing::Values(
        ArticleList{},
        ArticleList{
            {"First title", "First author", "First text"},
            {"Second title", "Second author", "Second text"}
        }
    )
);

using ArticleErrorCase = std::pair<int, Protocol>;

class MemoryDatabaseParameterizedArticleErrorTest
    : public testing::TestWithParam<ArticleErrorCase> {
protected:
    MemoryDatabase database;

    void SetUp() override {
        database.createNewsGroup("Test group");
    }
};

TEST_P(MemoryDatabaseParameterizedArticleErrorTest, ReadingArticleIsRejected) {
    auto groups = database.listNewsGroups();
    ASSERT_EQ(groups.size(), 1u);
    const auto [groupOffset, expectedCode] = GetParam();
    const int groupId = groups.front().getId() + groupOffset;

    try {
        database.getArticle(groupId, 1);
        FAIL() << "Reading an article should throw ServerException";
    } catch (const ServerException& error) {
        EXPECT_EQ(error.getCode(), expectedCode);
    }
}

TEST_P(MemoryDatabaseParameterizedArticleErrorTest, DeletingArticleIsRejected) {
    auto groups = database.listNewsGroups();
    ASSERT_EQ(groups.size(), 1u);
    const auto [groupOffset, expectedCode] = GetParam();
    const int existingGroupId = groups.front().getId();
    const int groupId = existingGroupId + groupOffset;

    try {
        database.deleteArticle(groupId, 1);
        FAIL() << "Deleting an article should throw ServerException";
    } catch (const ServerException& error) {
        EXPECT_EQ(error.getCode(), expectedCode);
    }

    EXPECT_TRUE(database.listArticlesInNewsGroup(existingGroupId).empty());
}

INSTANTIATE_TEST_SUITE_P(
    ArticleErrors,
    MemoryDatabaseParameterizedArticleErrorTest,
    testing::Values(
        ArticleErrorCase{1, Protocol::ERR_NG_DOES_NOT_EXIST},
        ArticleErrorCase{0, Protocol::ERR_ART_DOES_NOT_EXIST}
    )
);

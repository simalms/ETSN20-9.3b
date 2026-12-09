#include <gtest/gtest.h>

#include "common/network/serverexception.h"
#include "server/database/memorydatabase.h"

class MemoryDatabaseTest : public testing::Test {
protected:
    MemoryDatabase database;

    void SetUp() override {
        database.createNewsGroup("Test group");
    }
};

TEST_F(MemoryDatabaseTest, CreatedNewsGroupAppearsInList) {
    const auto groups = database.listNewsGroups();

    ASSERT_EQ(groups.size(), 1u);
    EXPECT_EQ(groups.front().name, "Test group");
}

TEST_F(MemoryDatabaseTest, NewDatabaseHasNoNewsGroups) {
    MemoryDatabase emptyDatabase;

    EXPECT_TRUE(emptyDatabase.listNewsGroups().empty());
}

TEST_F(MemoryDatabaseTest, CreatedNewsGroupsAppearInIdOrder) {
    database.createNewsGroup("Another group");

    auto groups = database.listNewsGroups();

    ASSERT_EQ(groups.size(), 2u);
    EXPECT_EQ(groups[0].name, "Test group");
    EXPECT_EQ(groups[1].name, "Another group");
    EXPECT_LT(groups[0].getId(), groups[1].getId());
}

TEST_F(MemoryDatabaseTest, DuplicateNewsGroupNameIsRejected) {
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

TEST_F(MemoryDatabaseTest, DeletedNewsGroupLeavesOtherGroupsUnchanged) {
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

TEST_F(MemoryDatabaseTest, DeletingMissingNewsGroupIsRejected) {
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

TEST_F(MemoryDatabaseTest, ListingArticlesInMissingNewsGroupIsRejected) {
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

TEST_F(MemoryDatabaseTest, CreatingArticleInMissingNewsGroupIsRejected) {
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

TEST_F(MemoryDatabaseTest, ReadingArticleFromMissingNewsGroupIsRejected) {
    auto groups = database.listNewsGroups();
    ASSERT_EQ(groups.size(), 1u);
    const int missingId = groups.front().getId() + 1;

    try {
        database.getArticle(missingId, 1);
        FAIL() << "Reading from a missing group should throw ServerException";
    } catch (const ServerException& error) {
        EXPECT_EQ(error.getCode(), Protocol::ERR_NG_DOES_NOT_EXIST);
    }
}

TEST_F(MemoryDatabaseTest, DeletingArticleFromMissingNewsGroupIsRejected) {
    auto groups = database.listNewsGroups();
    ASSERT_EQ(groups.size(), 1u);
    const int missingId = groups.front().getId() + 1;

    try {
        database.deleteArticle(missingId, 1);
        FAIL() << "Deleting from a missing group should throw ServerException";
    } catch (const ServerException& error) {
        EXPECT_EQ(error.getCode(), Protocol::ERR_NG_DOES_NOT_EXIST);
    }
}

TEST_F(MemoryDatabaseTest, NewNewsGroupHasNoArticles) {
    auto groups = database.listNewsGroups();
    ASSERT_EQ(groups.size(), 1u);

    EXPECT_TRUE(database.listArticlesInNewsGroup(groups.front().getId()).empty());
}

TEST_F(MemoryDatabaseTest, CreatedArticlesCanBeListedAndRead) {
    auto groups = database.listNewsGroups();
    ASSERT_EQ(groups.size(), 1u);
    const int groupId = groups.front().getId();

    database.createArticle(groupId, "First title", "First author", "First text");
    database.createArticle(groupId, "Second title", "Second author", "Second text");

    auto articles = database.listArticlesInNewsGroup(groupId);
    ASSERT_EQ(articles.size(), 2u);
    EXPECT_LT(articles[0].getId(), articles[1].getId());
    EXPECT_EQ(articles[0].getTitle(), "First title");
    // EXPECT_EQ(articles[0].getAuthor(), "First author");
    EXPECT_EQ(articles[0].getAuthorName(), "First author");
    EXPECT_EQ(articles[0].getText(), "First text");
    EXPECT_EQ(articles[1].getTitle(), "Second title");
    // EXPECT_EQ(articles[1].getAuthor(), "Second author");
    EXPECT_EQ(articles[1].getAuthorName(), "Second author");
    EXPECT_EQ(articles[1].getText(), "Second text");

    auto& firstArticle = database.getArticle(groupId, articles[0].getId());
    EXPECT_EQ(firstArticle.getId(), articles[0].getId());
    EXPECT_EQ(firstArticle.getTitle(), "First title");
    // EXPECT_EQ(firstArticle.getAuthor(), "First author");
    EXPECT_EQ(firstArticle.getAuthorName(), "First author");
    EXPECT_EQ(firstArticle.getText(), "First text");

    auto& secondArticle = database.getArticle(groupId, articles[1].getId());
    EXPECT_EQ(secondArticle.getId(), articles[1].getId());
    EXPECT_EQ(secondArticle.getTitle(), "Second title");
    // EXPECT_EQ(secondArticle.getAuthor(), "Second author");
    EXPECT_EQ(secondArticle.getAuthorName(), "Second author");
    EXPECT_EQ(secondArticle.getText(), "Second text");
}

TEST_F(MemoryDatabaseTest, DeletedArticleLeavesOtherArticlesUnchanged) {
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
    // Before: EXPECT_EQ(remainingArticles.front().getAuthor(), "Second author");
    EXPECT_EQ(remainingArticles.front().getAuthorName(), "Second author");
    EXPECT_EQ(remainingArticles.front().getText(), "Second text");
}

TEST_F(MemoryDatabaseTest, ReadingMissingArticleIsRejected) {
    auto groups = database.listNewsGroups();
    ASSERT_EQ(groups.size(), 1u);
    const int groupId = groups.front().getId();

    try {
        database.getArticle(groupId, 1);
        FAIL() << "Reading a missing article should throw ServerException";
    } catch (const ServerException& error) {
        EXPECT_EQ(error.getCode(), Protocol::ERR_ART_DOES_NOT_EXIST);
    }
}

TEST_F(MemoryDatabaseTest, DeletingMissingArticleIsRejected) {
    auto groups = database.listNewsGroups();
    ASSERT_EQ(groups.size(), 1u);
    const int groupId = groups.front().getId();

    try {
        database.deleteArticle(groupId, 1);
        FAIL() << "Deleting a missing article should throw ServerException";
    } catch (const ServerException& error) {
        EXPECT_EQ(error.getCode(), Protocol::ERR_ART_DOES_NOT_EXIST);
    }

    EXPECT_TRUE(database.listArticlesInNewsGroup(groupId).empty());
}

#include "GameDependencies.h"
#include "CDClientDatabase.h"
#include <filesystem>
#include <fstream>
#include <random>
#include "Character.h"
#include "dPlus/Practice.h"
#include "dPlus/Vouchers.h"
#include "dPlus/ConcertStage.h"
#include "dPlus/LiveConcert.h"
#include "SlashCommandHandler.h"
#include "PositionUpdate.h"
#include "ePlayerFlag.h"
#include "Entity.h"
#include "tinyxml2.h"
#include "BuffComponent.h"
#include "CharacterComponent.h"

class SavingTest : public GameDependenciesTest {
protected:
	std::unique_ptr<Entity> entity;
	std::unique_ptr<Character> character;
	tinyxml2::XMLDocument doc;
	tinyxml2::XMLPrinter printer{ 0, true, 0 };

	void SetUp() override {
		SetUpDependencies();
		Game::zoneManager->LoadZone(LWOZONEID(1800, 2, 0));
		static_cast<dServerMock*>(Game::server)->SetZoneId(1800);

		entity = std::make_unique<Entity>(1, GameDependenciesTest::info);
		character = std::make_unique<Character>(1, nullptr);

		doc.LoadFile("./test_xml_data.xml");

		entity->SetCharacter(character.get());
		character->SetEntity(entity.get());

		doc.Print(&printer);
		character->_setXmlData(printer.CStr());
		printer.ClearBuffer();

		character->_doQuickXMLDataParse();
		character->LoadXmlRespawnCheckpoints();

		entity->AddComponent<CharacterComponent>(-1, character.get(), UNASSIGNED_SYSTEM_ADDRESS)->LoadFromXml(entity->GetCharacter()->GetXMLDoc());
	}

	// Model a faction join by loading a fresh character snapshot. The headless
	// fixture has no parent User and cannot send interactive flag notifications.
	void LoadFaction(bool joined) {
		if (!CDClientDatabase::isConnected) {
			CDClientDatabase::Connect(":memory:");
			CDClientDatabase::ExecuteDML("CREATE TABLE PlayerFlags(id INTEGER, SessionOnly INTEGER, OnlySetByServer INTEGER, SessionZoneOnly INTEGER)");
		}
		auto* flags = doc.RootElement()->FirstChildElement("flag");
		auto* bucket = flags->FirstChildElement("f");
		while (bucket && bucket->IntAttribute("id") != 0) bucket = bucket->NextSiblingElement("f");
		ASSERT_NE(nullptr, bucket);
		const uint64_t faction = (uint64_t{1} << ePlayerFlag::JOINED_A_FACTION) |
			(uint64_t{1} << ePlayerFlag::ASSEMBLY_FACTION);
		const auto bits = bucket->Unsigned64Attribute("v");
		bucket->SetAttribute("v", joined ? bits | faction : bits & ~faction);
		tinyxml2::XMLPrinter out(nullptr, true);
		doc.Print(&out);
		entity->SetCharacter(nullptr);
		entity.reset();
		entity = std::make_unique<Entity>(1, GameDependenciesTest::info);
		character = std::make_unique<Character>(1, nullptr);
		entity->SetCharacter(character.get());
		character->SetEntity(entity.get());
		character->_setXmlData(out.CStr());
		character->_doQuickXMLDataParse();
		character->LoadXmlRespawnCheckpoints();
		entity->AddComponent<CharacterComponent>(-1, character.get(), UNASSIGNED_SYSTEM_ADDRESS)->LoadFromXml(character->GetXMLDoc());
	}

	void TearDown() override {
		entity->SetCharacter(nullptr);

		entity.reset();
		character.reset();

		TearDownDependencies();
	}
};

TEST_F(SavingTest, CharacterComponentTest) {
	// Print the original XML data
	// character->GetXMLDoc().Print(&printer);
	// std::string xmlDataOriginal(printer.CStr());
	// printer.ClearBuffer();
	// std::ofstream oldXml("./test_xml_data_original.xml");
	// oldXml << xmlDataOriginal;

	auto* characterComponent = entity->GetComponent<CharacterComponent>();

	// Update the xml document so its been run through the saver
	character->SaveXMLToDatabase();

	// Reload the component and character from the now updated xml data
	const auto prevTotalTime = characterComponent->GetTotalTimePlayed();
	character->_doQuickXMLDataParse();
	entity->AddComponent<CharacterComponent>(-1, character.get(), UNASSIGNED_SYSTEM_ADDRESS);
	characterComponent->LoadFromXml(entity->GetCharacter()->GetXMLDoc());

	// Check that the buff component is the same as before which means resaving data and loading it back in didn't change anything
	ASSERT_EQ("32114;69;343;13;163;2;181;2;388;252;146;24451;25;9022;41898;42186;42524;4404;0;0;0;0;0;0;0;0;0;", characterComponent->StatisticsToString());

	// need a variable because the macros do not support {}
	constexpr std::array<uint64_t, 4> correctCodes = { 1073741968, 0, 0, 0 };
	ASSERT_EQ(correctCodes, characterComponent->GetClaimCodes());
	ASSERT_EQ(1, characterComponent->m_Character->GetEyebrows());
	ASSERT_EQ(2, characterComponent->m_Character->GetEyes());
	ASSERT_EQ(9, characterComponent->m_Character->GetHairColor());
	ASSERT_EQ(8, characterComponent->m_Character->GetHairStyle());
	ASSERT_EQ(3, characterComponent->m_Character->GetPantsColor());
	ASSERT_EQ(27634704, characterComponent->m_Character->GetLeftHand());
	ASSERT_EQ(3, characterComponent->m_Character->GetMouth());
	ASSERT_EQ(27187396, characterComponent->m_Character->GetRightHand());
	ASSERT_EQ(13, characterComponent->m_Character->GetShirtColor());
	ASSERT_EQ(7510, characterComponent->GetUScore());
	ASSERT_EQ(300, characterComponent->GetReputation());
	ASSERT_EQ(u"0:1:4719+1:4720+1:4721", characterComponent->GetLastRocketConfig());
	ASSERT_EQ(prevTotalTime, characterComponent->GetTotalTimePlayed());

	const std::map<LWOMAPID, ZoneStatistics> correctZoneStats =
	{
	{ 1000, { .m_AchievementsCollected = 0, .m_BricksCollected = 0, .m_CoinsCollected = 4, .m_EnemiesSmashed = 0, .m_QuickBuildsCompleted = 0 } },
	{ 1100, { .m_AchievementsCollected = 1, .m_BricksCollected = 54, .m_CoinsCollected = 584, .m_EnemiesSmashed = 34, .m_QuickBuildsCompleted = 0 } },
	{ 1101, { .m_AchievementsCollected = 7, .m_BricksCollected = 0, .m_CoinsCollected = 750, .m_EnemiesSmashed = 100, .m_QuickBuildsCompleted = 7 } },
	{ 1200, { .m_AchievementsCollected = 51, .m_BricksCollected = 9, .m_CoinsCollected = 26724, .m_EnemiesSmashed = 0, .m_QuickBuildsCompleted = 3 } },
	{ 1250, { .m_AchievementsCollected = 1, .m_BricksCollected = 1, .m_CoinsCollected = 158, .m_EnemiesSmashed = 15, .m_QuickBuildsCompleted = 1 } },
	{ 1800, { .m_AchievementsCollected = 4, .m_BricksCollected = 5, .m_CoinsCollected = 3894, .m_EnemiesSmashed = 14, .m_QuickBuildsCompleted = 2 } },
	};

	ASSERT_EQ(correctZoneStats, characterComponent->GetZoneStatistics());

	// Fails currently due to not reading style from xml
	// Should the value be fixed, this test will fail and will match the above
	// only then will this comment be removed.
	ASSERT_NE(27, characterComponent->m_Character->GetShirtStyle());
}

TEST_F(SavingTest, PlusFreightRoundTrip) {
	using Plus::Event;
	using Plus::Result;
	ASSERT_EQ(Plus::Freight::None, Plus::ReadFreight(character->GetXMLDoc()));
	character->SaveXMLToDatabase();
	character->_doQuickXMLDataParse();
	ASSERT_EQ(Plus::Freight::None, Plus::ReadFreight(character->GetXMLDoc()));

	// The fixture owns Game::config and deletes its replacement in TearDown.
	auto testConfig = std::make_unique<dConfig>(std::filesystem::absolute("freight-test.ini").string());
	delete Game::config;
	Game::config = testConfig.release();
	ASSERT_EQ(Result::Ignored, character->StageFreightEvent(Event::StandAtSwitch));
	ASSERT_EQ(Result::Saved, character->StageFreightEvent(Event::BraceTurnout));
	ASSERT_EQ(Result::Opening, character->StageFreightEvent(Event::FarSensor));
	ASSERT_EQ(Result::Saved, character->StageFreightEvent(Event::DeliverA));
	character->SaveXMLToDatabase();
	character->_doQuickXMLDataParse();
	ASSERT_EQ(Plus::Freight::LoadA, Plus::ReadFreight(character->GetXMLDoc()));
	ASSERT_EQ(Result::Ignored, character->StageFreightEvent(Event::DeliverA));
	ASSERT_EQ(Result::Chapter, character->StageFreightEvent(Event::DeliverB));
	character->SaveXMLToDatabase();
	character->_doQuickXMLDataParse();
	ASSERT_EQ(Plus::Freight::Clear, Plus::ReadFreight(character->GetXMLDoc()));
	ASSERT_EQ(Result::Ignored, character->StageFreightEvent(Event::FarSensor));
	ASSERT_EQ(7510, entity->GetComponent<CharacterComponent>()->GetUScore());
}

TEST_F(SavingTest, PlusSQLiteReconnect) {
	// Never open a configured user database, even if an environment override exists.
	namespace fs = std::filesystem;
	const auto dir = fs::temp_directory_path() / ("dlu-plus-" + std::to_string(std::random_device{}()));
	ASSERT_TRUE(fs::create_directory(dir));
	struct Cleanup {
		fs::path dir;
		~Cleanup() {
			Database::Destroy();
			Database::_setDatabase(new TestSQLDatabase());
			std::error_code error;
			for (const auto name : {"profile.db-wal", "profile.db-shm", "profile.db-journal", "profile.db", "test.ini"}) {
				fs::remove(dir / name, error);
			}
			fs::remove(dir, error);
		}
	} cleanup{dir};

	const auto path = (dir / "profile.db").string();
	const auto ini = dir / "test.ini";
	{
		std::ofstream config(ini);
		config << "database_type=sqlite\nplus_concert=1\nplus_freight_checkpoints=1\nplus_reward_test_mode=1\nsqlite_database_path=" << path << '\n';
		ASSERT_TRUE(config.good());
	}
	auto isolated = std::make_unique<dConfig>(ini.string());
	ASSERT_EQ("sqlite", isolated->GetValue("database_type"));
	ASSERT_EQ(path, isolated->GetValue("sqlite_database_path"));
	ASSERT_FALSE(fs::exists(path));
	Database::Destroy();
	delete Game::config;
	Game::config = isolated.release();
	Database::Connect();
	auto* db = Database::Get();
	db->ExecuteCustomQuery("CREATE TABLE charxml (id BIGINT NOT NULL PRIMARY KEY, xml_data TEXT NOT NULL)");
	const auto original = character->GetXMLData();
	db->InsertCharacterXml(1, original);
	db->InsertCharacterXml(2, original);

	// Supply the four build observations, then use the production chat command
	// and position observer to play the phrases with a real SQLite character.
	using namespace Plus::LiveConcert;
	tinyxml2::XMLDocument concert;
	auto* stage = concert.NewElement("NS01");
	concert.InsertEndChild(stage);
	ASSERT_TRUE(Instrument(5846).empty()); // a laser is not an instrument
	for (int lot : {4042, 4039, 4041, 4040}) {
		ASSERT_FALSE(Play(*stage, Instrument(lot)).invalid);
		ASSERT_TRUE(character->SavePilotCheckpoint(*stage));
	}
	ASSERT_EQ(15, stage->IntAttribute("stations"));
	auto* mock = static_cast<dServerMock*>(Game::server);
	mock->SetZoneId(1200);
	Plus::LiveConcert::Register();
	auto command = [&](const std::u16string& input) {
		SlashCommandHandler::HandleChatCommand(input, entity.get(), UNASSIGNED_SYSTEM_ADDRESS);
	};
	auto step = [&](int pad, float y = 258.6f, bool grounded = true) {
		PositionUpdate update;
		update.position = NiPoint3(Pads[pad - 1].x, y, Pads[pad - 1].z);
		update.onGround = grounded;
		Entity::OnPlayerPositionUpdate.Notify(entity.get(), update);
	};
	auto phrase = [&]() {
		return character->GetXMLDoc().RootElement()->FirstChildElement("plus")->FirstChildElement("NS01")->IntAttribute("group");
	};
	character->SetPlayerFlag(ePlayerFlag::JOINED_A_FACTION, false);
	command(u"/concert");
	ASSERT_TRUE(entity->GetVar<std::string>(u"plusConcert").empty());
	character->SetPlayerFlag(ePlayerFlag::JOINED_A_FACTION, true);
	command(u"/concert");
	ASSERT_FALSE(entity->GetVar<std::string>(u"plusConcert").empty());
	step(1, 252.0f);
	step(1, 258.6f, false);
	for (int pad : {1, 1, 2, 3, 4}) step(pad);
	ASSERT_EQ(1, phrase());
	command(u"/concert off");
	Database::Destroy();
	Database::Connect();
	db = Database::Get();
	character->_setXmlData(db->GetCharacterXml(1));
	character->_doQuickXMLDataParse();
	ASSERT_EQ(1, phrase());
	command(u"/concert");
	for (int pad : {4, 3, 1, 2}) step(pad);
	ASSERT_EQ(2, phrase());
	for (int pad : {1, 2, 3, 4}) step(pad);
	ASSERT_EQ(2, phrase()); // the fifth pulse has not been found
	for (int pad : {5, 2, 1, 4, 3}) step(pad);
	ASSERT_EQ(3, phrase());
	ASSERT_TRUE(entity->GetVar<std::string>(u"plusConcert").empty());
	ASSERT_EQ(character->GetXMLData(), db->GetCharacterXml(1));
	ASSERT_EQ(original, db->GetCharacterXml(2));
	ASSERT_FALSE(character->GetXMLDoc().RootElement()->FirstChildElement("plus")->FirstChildElement("rewards"));
	mock->SetZoneId(1800);

	using Plus::Event;
	using Plus::Result;
	ASSERT_EQ(Result::Saved, character->StageFreightEvent(Event::BraceTurnout));
	ASSERT_EQ(Result::Opening, character->StageFreightEvent(Event::FarSensor));
	ASSERT_EQ(Result::Saved, character->StageFreightEvent(Event::DeliverA));
	character->SaveXMLToDatabase();
	const auto saved = db->GetCharacterXml(1);
	ASSERT_EQ(character->GetXMLData(), saved);
	ASSERT_NE(original, saved);

	// Simulate losing the second delivery before commit.
	db->SetAutoCommit(false);
	ASSERT_EQ(Result::Chapter, character->StageFreightEvent(Event::DeliverB));
	character->SaveXMLToDatabase();
	ASSERT_NE(saved, db->GetCharacterXml(1));
	db->ExecuteCustomQuery("ROLLBACK");
	Database::Destroy();
	Database::Connect();
	ASSERT_EQ(saved, Database::Get()->GetCharacterXml(1));
	character->_setXmlData(Database::Get()->GetCharacterXml(1));
	character->_doQuickXMLDataParse();
	ASSERT_EQ(Result::Ignored, character->StageFreightEvent(Event::DeliverA));
	ASSERT_EQ(Result::Chapter, character->StageFreightEvent(Event::DeliverB));
	character->SaveXMLToDatabase();
	Database::Destroy();
	Database::Connect();
	character->_setXmlData(Database::Get()->GetCharacterXml(1));
	character->_doQuickXMLDataParse();
	ASSERT_EQ(Plus::Freight::Clear, Plus::ReadFreight(character->GetXMLDoc()));
	ASSERT_EQ(Result::Ignored, character->StageFreightEvent(Event::DeliverB));
	ASSERT_EQ(original, Database::Get()->GetCharacterXml(2));

	using Plus::Award;
	using Plus::Settlement;
	ASSERT_EQ(Settlement::Invalid, character->CommitPlusReward(Award::NS01));
	ASSERT_EQ(Settlement::Committed, character->CommitPlusReward(Award::Enroll));
	const auto prior = character->GetXMLData();
	const auto initialCoins = character->GetCoins();
	auto* stats = entity->GetComponent<CharacterComponent>();
	const auto initialScore = stats->GetUScore();
	ASSERT_EQ(Settlement::Committed, character->CommitPlusReward(Award::NS01));
	ASSERT_EQ(initialScore + 2125, stats->GetUScore());
	const auto paid = character->GetXMLData();
	ASSERT_EQ(paid, Database::Get()->GetCharacterXml(1));
	ASSERT_FALSE(Database::Get()->CompareAndSetXml(1, prior, original));

	// A session loaded before the payment cannot publish a different reward or an autosave.
	character->_setXmlData(prior);
	character->_doQuickXMLDataParse();
	stats->SetUScore(initialScore);
	ASSERT_EQ(Settlement::Conflict, character->CommitPlusReward(Award::AG03));
	ASSERT_EQ(initialScore, stats->GetUScore());
	ASSERT_EQ(prior, character->GetXMLData());
	ASSERT_FALSE(character->WriteToDatabase());
	ASSERT_EQ(paid, Database::Get()->GetCharacterXml(1));

	Database::Destroy();
	Database::Connect();
	character->_setXmlData(Database::Get()->GetCharacterXml(1));
	character->_doQuickXMLDataParse();
	stats->LoadFromXml(character->GetXMLDoc());
	ASSERT_EQ(Settlement::Duplicate, character->CommitPlusReward(Award::NS01));
	ASSERT_EQ(Settlement::Committed, character->CommitPlusReward(Award::S602Open));
	ASSERT_EQ(Settlement::Committed, character->CommitPlusReward(Award::S602Clear));
	ASSERT_EQ(initialScore + 4250 + 6890, stats->GetUScore());
	ASSERT_EQ(initialCoins + 3000, character->GetCoins());
	character->SaveXMLToDatabase();
	Database::Destroy();
	Database::Connect();
	character->_setXmlData(Database::Get()->GetCharacterXml(1));
	character->_doQuickXMLDataParse();
	ASSERT_EQ(Settlement::Duplicate, character->CommitPlusReward(Award::S602Clear));
	const auto* rewards = character->GetXMLDoc().RootElement()->FirstChildElement("plus")->FirstChildElement("rewards");
	ASSERT_TRUE(rewards);
	ASSERT_EQ(60, rewards->IntAttribute("tokens"));
	ASSERT_STREQ("pending", rewards->Attribute("voucher2"));
	Plus::Fitting choice{2, 2002, 7002, 10, 15, true, true, false, false, false, false};
	const auto before = character->GetXMLData();
	ASSERT_EQ(Settlement::Invalid, character->ReservePlusFitting(choice));
	ASSERT_EQ(before, Database::Get()->GetCharacterXml(1));
	choice.space = true;
	ASSERT_EQ(Settlement::Committed, character->ReservePlusFitting(choice));
	ASSERT_FALSE(Database::Get()->CompareAndSetXml(1, before, original));
	Database::Destroy();
	Database::Connect();
	character->_setXmlData(Database::Get()->GetCharacterXml(1));
	character->_doQuickXMLDataParse();
	ASSERT_EQ(Settlement::Duplicate, character->ReservePlusFitting(choice));
	ASSERT_EQ(Settlement::Invalid, character->ConfirmPlusFitting({2, 2002, 7002, 1, 1}));
	ASSERT_EQ(Settlement::Committed, character->ConfirmPlusFitting({2, 2002, 7002, 1, 0}));
	Database::Destroy();
	Database::Connect();
	character->_setXmlData(Database::Get()->GetCharacterXml(1));
	character->_doQuickXMLDataParse();
	ASSERT_EQ(Settlement::Duplicate, character->ConfirmPlusFitting({2, 2002, 7002, 1, 0}));
	ASSERT_EQ(Settlement::Duplicate, character->ReservePlusFitting(choice));
	ASSERT_EQ(initialCoins + 3000, character->GetCoins());
	ASSERT_EQ(original, Database::Get()->GetCharacterXml(2));
}

TEST(PlusPractice, KnightAndEngineer) {
	using namespace Plus;
	tinyxml2::XMLDocument profile;
	ASSERT_EQ(tinyxml2::XML_SUCCESS, profile.Parse("<obj><char cc='10' ls='40870'/></obj>"));
	const Eligibility eligible{30, true, true, true};
	ASSERT_EQ(Settlement::Staged, StageReward(profile, Award::Enroll));
	ASSERT_FALSE(Attempt::Start(profile, Kit::Knight, eligible, 0, 10));
	ASSERT_EQ(Settlement::Staged, StageReward(profile, Award::NS01));
	ASSERT_EQ(Settlement::Staged, StageReward(profile, Award::AG03));
	ASSERT_FALSE(Attempt::Start(profile, Kit::Knight, {29, true, true, true}, 0, 10));
	ASSERT_FALSE(Attempt::Start(profile, Kit::Knight, {30, false, true, true}, 0, 10));
	auto k = Attempt::Start(profile, Kit::Knight, eligible, 0, 10);
	ASSERT_TRUE(k);
	ASSERT_FALSE(k->Warning(1999));
	ASSERT_TRUE(k->Warning(2000));
	ASSERT_TRUE(k->Cast(4, 3500));
	ASSERT_TRUE(k->Charge(4000, true, false));
	ASSERT_FALSE(k->Charge(4000, true, false));
	ASSERT_TRUE(k->Cast(4, 13900));
	ASSERT_TRUE(k->Charge(14000, true, false));
	ASSERT_TRUE(k->Cast(5, 23000));
	ASSERT_FALSE(k->Cast(6, 23500));
	ASSERT_TRUE(k->Charge(24000, true, true));
	ASSERT_TRUE(k->Passed());
	ASSERT_TRUE(k->Stage(profile));
	ASSERT_TRUE(k->Stage(profile));
	tinyxml2::XMLPrinter saved(nullptr, true);
	profile.Print(&saved);
	tinyxml2::XMLDocument restored;
	ASSERT_EQ(tinyxml2::XML_SUCCESS, restored.Parse(saved.CStr()));
	ASSERT_FALSE(k->Stage(restored));
	auto* plus = restored.RootElement()->FirstChildElement("plus");
	ASSERT_TRUE(plus->FirstChildElement("knight")->BoolAttribute("mastered"));
	ASSERT_FALSE(plus->FirstChildElement("knight")->NextSiblingElement("knight"));
	ASSERT_FALSE(plus->FirstChildElement("engineer"));
	auto retry = Attempt::Start(restored, Kit::Knight, eligible, 25000, 10);
	ASSERT_TRUE(retry);
	ASSERT_FALSE(retry->Cast(5, 25000));
	ASSERT_TRUE(retry->Cast(4, 28000));
	ASSERT_FALSE(retry->Charge(29000, true, false));
	ASSERT_FALSE(retry->Passed());
	ASSERT_TRUE(retry->Stage(restored));
	ASSERT_TRUE(plus->FirstChildElement("knight")->BoolAttribute("mastered"));

	auto e = Attempt::Start(restored, Kit::Engineer, eligible, 50000, 10);
	ASSERT_TRUE(e);
	ASSERT_TRUE(e->Cast(1, 50000));
	ASSERT_TRUE(e->Cast(3, 50001));
	ASSERT_FALSE(e->CourierCrossed(50010));
	ASSERT_TRUE(e->Cast(5, 50020));
	ASSERT_TRUE(e->CourierCrossed(50600));
	ASSERT_FALSE(e->BridgeCompleted(50700));
	ASSERT_TRUE(e->Cast(4, 51001));
	ASSERT_TRUE(e->BridgeCompleted(52000));
	ASSERT_TRUE(e->Passed());
	ASSERT_TRUE(e->Stage(restored));
	ASSERT_TRUE(plus->FirstChildElement("engineer")->BoolAttribute("mastered"));
	auto timeout = Attempt::Start(restored, Kit::Engineer, eligible, 100000, 10);
	ASSERT_TRUE(timeout);
	ASSERT_FALSE(timeout->Cast(1, 145000));
}

TEST_F(SavingTest, ExpeditionPayout) {
	LoadFaction(true);
	// Never open a configured user database, even if an environment override exists.
	namespace fs = std::filesystem;
	const auto dir = fs::temp_directory_path() / ("dlu-plus-" + std::to_string(std::random_device{}()));
	ASSERT_TRUE(fs::create_directory(dir));
	struct Cleanup {
		fs::path dir;
		~Cleanup() {
			Database::Destroy();
			Database::_setDatabase(new TestSQLDatabase());
			std::error_code error;
			for (const auto name : {"profile.db-wal", "profile.db-shm", "profile.db-journal", "profile.db", "test.ini"}) {
				fs::remove(dir / name, error);
			}
			fs::remove(dir, error);
		}
	} cleanup{dir};

	const auto path = (dir / "profile.db").string();
	const auto ini = dir / "test.ini";
	{
		std::ofstream config(ini);
		config << "database_type=sqlite\nplus_worlds=1\nsqlite_database_path=" << path << '\n';
		ASSERT_TRUE(config.good());
	}
	auto isolated = std::make_unique<dConfig>(ini.string());
	ASSERT_EQ("sqlite", isolated->GetValue("database_type"));
	ASSERT_EQ(path, isolated->GetValue("sqlite_database_path"));
	ASSERT_FALSE(fs::exists(path));
	Database::Destroy();
	delete Game::config;
	Game::config = isolated.release();
	Database::Connect();
	auto* db = Database::Get();
	db->ExecuteCustomQuery("CREATE TABLE charxml (id BIGINT NOT NULL PRIMARY KEY, xml_data TEXT NOT NULL)");
	const auto original = character->GetXMLData();
	db->InsertCharacterXml(1, original);
	db->ExecuteCustomQuery("CREATE TABLE mail (id INTEGER PRIMARY KEY, sender_id INTEGER, sender_name TEXT, receiver_id INTEGER, receiver_name TEXT, time_sent INTEGER, subject TEXT, body TEXT, attachment_id INTEGER, attachment_lot INTEGER, attachment_subkey INTEGER, attachment_count INTEGER, was_read INTEGER)");
	Game::zoneManager->LoadZone(LWOZONEID(1604, 2, 62004));
	static_cast<dServerMock*>(Game::server)->SetZoneId(1604);

	const auto initialCoins = character->GetCoins();
	const auto score = entity->GetComponent<CharacterComponent>()->GetUScore();
	tinyxml2::XMLDocument job;
	auto* crane = job.NewElement("PP02");
	job.InsertEndChild(crane);
	for (auto action : {"untangle", "flood", "east", "lower", "half", "half"}) {
		Plus::Pilot::Room room{*crane, action, false, false, 1000};
		ASSERT_FALSE(Plus::Pilot::Crane(room).invalid);
		ASSERT_TRUE(character->SavePilotCheckpoint(*crane));
	}
	ASSERT_EQ(score + 2125 + 6890, entity->GetComponent<CharacterComponent>()->GetUScore());
	ASSERT_EQ(initialCoins + 3000, character->GetCoins());
	ASSERT_TRUE(character->SavePilotCheckpoint(*crane));
	Database::Destroy();
	Database::Connect();
	db = Database::Get();
	auto mail = db->GetMailForPlayer(1, 20);
	ASSERT_EQ(1u, mail.size());
	EXPECT_EQ(60, mail.front().itemCount);
	EXPECT_GE(mail.front().itemLOT, 8318);
	EXPECT_LE(mail.front().itemLOT, 8321);

	// Take both finales and the second chapter on the same reopened character.
	auto play = [&](const char* tag, auto encounter, std::initializer_list<std::pair<int, const char*>> actions) {
		tinyxml2::XMLDocument route;
		auto* state = route.NewElement(tag);
		route.InsertEndChild(state);
		for (const auto& [time, action] : actions) {
			Plus::Pilot::Room room{*state, action, false, false, time};
			ASSERT_FALSE(encounter(room).invalid);
			ASSERT_TRUE(character->SavePilotCheckpoint(*state));
		}
		ASSERT_TRUE(character->SavePilotCheckpoint(*state));
	};
	play("PPStatue", Plus::Pilot::Statue, {{1000,"bell"}, {2000,"copy"}, {3000,"build"}, {4000,"pickup"},
		{5000,"build"}, {6000,"distract"}, {7000,"east"}, {8000,"place"}});
	Game::zoneManager->LoadZone(LWOZONEID(1602, 3, 62004));
	static_cast<dServerMock*>(Game::server)->SetZoneId(1602);
	play("S602Yard", Plus::Pilot::FreightYard, {{1000,"roof"}, {2000,"brace"}, {3000,"test"},
		{5000,""}, {6000,"pickup"}, {7000,"reinforce"}, {8000,"both"}});
	play("S6Drill", Plus::Pilot::Drill, {{1000,"bait-left"}, {6000,""}, {7000,"bait-right"},
		{13000,""}, {18000,""}, {19000,"step"}, {20000,"latch"}, {21000,"brick"}});
	EXPECT_EQ(initialCoins + 6000, character->GetCoins());
	EXPECT_EQ(score + 2 * (2125 + 6890), entity->GetComponent<CharacterComponent>()->GetUScore());
	EXPECT_EQ(Plus::Freight::Clear, Plus::ReadFreight(character->GetXMLDoc()));
	mail = db->GetMailForPlayer(1, 20);
	ASSERT_EQ(4u, mail.size());
	int tokens = 0, craneModels = 0, drillModels = 0;
	for (const auto& letter : mail) {
		if (letter.itemLOT == 11632) craneModels += letter.itemCount;
		else if (letter.itemLOT == 12505) drillModels += letter.itemCount;
		else if (letter.itemLOT >= 8318 && letter.itemLOT <= 8321) tokens += letter.itemCount;
	}
	EXPECT_EQ(120, tokens);
	EXPECT_EQ(1, craneModels);
	EXPECT_EQ(1, drillModels);
	EXPECT_EQ(character->GetXMLData(), db->GetCharacterXml(1));
}

#include "NsConcertInstrument.h"
#include "dPlus/LiveConcert.h"
#include "Inventory.h"
#include "GameMessages.h"
#include "Item.h"
#include "DestroyableComponent.h"
#include "EntityManager.h"
#include "QuickBuildComponent.h"
#include "SoundTriggerComponent.h"
#include "InventoryComponent.h"
#include "MissionComponent.h"
#include "eMissionState.h"
#include "eMissionTaskType.h"
#include "RenderComponent.h"

// Constants are at the bottom

void NsConcertInstrument::OnStartup(Entity* self) {
	self->SetVar<bool>(u"stopping", false);
	self->SetVar<bool>(u"beingPlayed", false);
	self->SetVar<LWOOBJID>(u"activePlayer", LWOOBJID_EMPTY);
	self->SetVar<LWOOBJID>(u"oldItemLeft", LWOOBJID_EMPTY);
	self->SetVar<LWOOBJID>(u"oldItemRight", LWOOBJID_EMPTY);
	self->SetVar<LWOOBJID>(u"loanLeft", LWOOBJID_EMPTY);
	self->SetVar<LWOOBJID>(u"loanRight", LWOOBJID_EMPTY);
}

void NsConcertInstrument::OnQuickBuildNotifyState(Entity* self, eQuickBuildState state) {
	if (state == eQuickBuildState::RESETTING || state == eQuickBuildState::OPEN) {
		const auto id = self->GetVar<LWOOBJID>(u"activePlayer");
		if (id == LWOOBJID_EMPTY) return;
		auto* player = Game::entityManager->GetEntity(id);
		StopPlayingInstrument(self, player);
		Cleanup(self, player);
	}
}

void NsConcertInstrument::OnQuickBuildComplete(Entity* self, Entity* target) {
	if (!target || !target->IsPlayer() || target->GetIsDead() || !music.contains(GetInstrumentLot(self)) ||
		self->GetVar<LWOOBJID>(u"activePlayer") != LWOOBJID_EMPTY) return;
	self->SetVar<LWOOBJID>(u"activePlayer", target->GetObjectID());
	Plus::LiveConcert::OnBuilt(self, target);
	// Resolve the current player on each tick. No borrowed player pointers survive a disconnect.
	self->AddTimer("startInstrument", 0.1f);
	self->AddTimer("positionInstrument", 0.2f);
}

void NsConcertInstrument::OnFireEventServerSide(Entity* self, Entity* sender, std::string args, int32_t param1,
	int32_t param2, int32_t param3) {
	if (args == "stopPlaying" && sender && sender->GetObjectID() == self->GetVar<LWOOBJID>(u"activePlayer")) {
		StopPlayingInstrument(self, sender);
	}
}

void NsConcertInstrument::OnTimerDone(Entity* self, std::string name) {
	const auto activePlayerID = self->GetVar<LWOOBJID>(u"activePlayer");
	if (activePlayerID == LWOOBJID_EMPTY)
		return;

	// If for some reason the player becomes null (for example an unexpected leave), we need to clean up
	const auto activePlayer = Game::entityManager->GetEntity(activePlayerID);
	if (name != "cleanupAfterStop" && (!activePlayer || activePlayer->GetIsDead())) {
		StopPlayingInstrument(self, activePlayer);
		return;
	}

	if (name == "startInstrument") {
		StartPlayingInstrument(self, activePlayer);
	} else if (name == "positionInstrument") {
		RepositionPlayer(self, activePlayer);
		if (hideInstrumentOnPlay.at(GetInstrumentLot(self))) self->SetNetworkVar<bool>(u"Hide", true);
	} else if (name == "playInstrument") {
		RenderComponent::PlayAnimation(activePlayer, animations.at(GetInstrumentLot(self)), 2.0f);
	} else if (name == "checkPlayer" && self->GetVar<bool>(u"beingPlayed")) {
		GameMessages::SendNotifyClientObject(self->GetObjectID(), u"checkMovement", 0, 0,
			activePlayer->GetObjectID(), "", UNASSIGNED_SYSTEM_ADDRESS);
		auto* stats = activePlayer->GetComponent<DestroyableComponent>();
		if (stats && stats->GetImagination() > 0) self->AddTimer("checkPlayer", updateFrequency);
		else StopPlayingInstrument(self, activePlayer);
	} else if (activePlayer != nullptr && name == "deductImagination" && self->GetVar<bool>(u"beingPlayed")) {
		auto* stats = activePlayer->GetComponent<DestroyableComponent>();
		if (stats)
			stats->SetImagination(stats->GetImagination() - instrumentImaginationCost);

		self->AddTimer("deductImagination", instrumentCostFrequency);
	} else if (name == "cleanupAfterStop") {
		Cleanup(self, activePlayer);

		auto* quickBuildComponent = self->GetComponent<QuickBuildComponent>();
		if (quickBuildComponent != nullptr)
			quickBuildComponent->ResetQuickBuild(false);

		self->Smash(self->GetObjectID(), eKillType::VIOLENT);
	} else if (activePlayer != nullptr && name == "achievement") {
		auto* missionComponent = activePlayer->GetComponent<MissionComponent>();
		if (missionComponent != nullptr) {
			missionComponent->ForceProgress(302, 462, self->GetLOT());
		}
		self->AddTimer("achievement2", 10.0f);
	} else if (activePlayer != nullptr && name == "achievement2") {
		auto* missionComponent = activePlayer->GetComponent<MissionComponent>();
		if (missionComponent != nullptr) {
			missionComponent->ForceProgress(602, achievementTaskID.at(GetInstrumentLot(self)), self->GetLOT());
		}
	}
}

void NsConcertInstrument::StartPlayingInstrument(Entity* self, Entity* player) {
	const auto instrumentLot = GetInstrumentLot(self);
	self->SetVar<bool>(u"beingPlayed", true);

	// Stuff to notify the player
	EquipInstruments(self, player);
	GameMessages::SendNotifyClientObject(self->GetObjectID(), u"startPlaying", 0, 0,
		player->GetObjectID(), "", UNASSIGNED_SYSTEM_ADDRESS);
	GameMessages::SendPlayCinematic(player->GetObjectID(), cinematics.at(instrumentLot), UNASSIGNED_SYSTEM_ADDRESS);
	self->AddTimer("playInstrument", 1.0f);

	for (auto* soundBox : Game::entityManager->GetEntitiesInGroup("Audio-Concert")) {
		auto* soundTrigger = soundBox->GetComponent<SoundTriggerComponent>();
		if (soundTrigger != nullptr) {
			soundTrigger->ActivateMusicCue(music.at(instrumentLot));
		}
	}

	// Add timers for deducting imagination and checking if the instruments can still be played
	self->AddTimer("checkPlayer", updateFrequency);
	self->AddTimer("deductImagination", instrumentCostFrequency);
	self->AddTimer("achievement", 20.0f);
}

void NsConcertInstrument::StopPlayingInstrument(Entity* self, Entity* player) {
	if (!self->GetVar<bool>(u"beingPlayed")) {
		// A disconnect or stop may arrive before the first timer fires.
		if (!self->GetVar<bool>(u"stopping")) {
			self->SetVar<bool>(u"stopping", true);
			self->CancelAllTimers();
			self->AddTimer("cleanupAfterStop", 0.0f);
		}
		return;
	}

	const auto instrumentLot = GetInstrumentLot(self);

	// Player might be null if they left
	if (player != nullptr) {
		auto* missions = player->GetComponent<MissionComponent>();
		if (missions != nullptr && missions->GetMissionState(176) == eMissionState::ACTIVE) {
			missions->Progress(eMissionTaskType::SCRIPT, self->GetLOT());
		}

		GameMessages::SendEndCinematic(player->GetObjectID(), cinematics.at(instrumentLot), UNASSIGNED_SYSTEM_ADDRESS, 1.0f);
		RenderComponent::PlayAnimation(player, smashAnimations.at(instrumentLot), 2.0f);
		GameMessages::SendNotifyClientObject(self->GetObjectID(), u"stopCheckingMovement", 0, 0,
			player->GetObjectID(), "", UNASSIGNED_SYSTEM_ADDRESS);
	}

	self->SetVar<bool>(u"beingPlayed", false);
	self->SetVar<bool>(u"stopping", true);

	for (auto* soundBox : Game::entityManager->GetEntitiesInGroup("Audio-Concert")) {
		auto* soundTrigger = soundBox->GetComponent<SoundTriggerComponent>();
		if (soundTrigger != nullptr) {
			soundTrigger->DeactivateMusicCue(music.at(instrumentLot));
		}
	}

	self->CancelAllTimers();
	self->AddTimer("cleanupAfterStop", instrumentSmashAnimationTime.at(instrumentLot));
}

void NsConcertInstrument::EquipInstruments(Entity* self, Entity* player) {
	auto* inventory = player->GetComponent<InventoryComponent>();
	if (!inventory) return;

	const auto equipped = inventory->GetEquippedItems();
	const auto stow = [&](const char* slot, const std::u16string& key) {
		const auto found = equipped.find(slot);
		if (found == equipped.end()) return;
		if (auto* item = inventory->FindItemById(found->second.id)) {
			self->SetVar<LWOOBJID>(key, found->second.id);
			item->UnEquip();
		}
	};
	stow("special_l", u"oldItemLeft");
	stow("special_r", u"oldItemRight");

	// Never borrow an existing stack or send a temporary prop to overflow mail.
	auto* bag = inventory->GetInventory(TEMP_ITEMS);
	const auto lend = [&](LOT lot, const std::u16string& key) {
		if (lot == LOT_NULL || !bag || bag->FindItemByLot(lot) || bag->FindEmptySlot() < 0) return;
		inventory->AddItem(lot, 1, eLootSourceType::NONE, TEMP_ITEMS, {}, LWOOBJID_EMPTY, false);
		if (auto* prop = bag->FindItemByLot(lot)) {
			self->SetVar<LWOOBJID>(key, prop->GetId());
			prop->Equip();
		}
	};
	lend(instrumentLotLeft.at(GetInstrumentLot(self)), u"loanLeft");
	lend(instrumentLotRight.at(GetInstrumentLot(self)), u"loanRight");
}

void NsConcertInstrument::Cleanup(Entity* self, Entity* player) {
	self->CancelAllTimers();
	self->SetVar<LWOOBJID>(u"activePlayer", LWOOBJID_EMPTY);
	self->SetVar<bool>(u"stopping", false);
	if (hideInstrumentOnPlay.at(GetInstrumentLot(self))) self->SetNetworkVar<bool>(u"Hide", false);

	auto* inventory = player ? player->GetComponent<InventoryComponent>() : nullptr;
	auto* bag = inventory ? inventory->GetInventory(TEMP_ITEMS) : nullptr;
	const auto reclaim = [&](const std::u16string& key) {
		const auto id = self->GetVar<LWOOBJID>(key);
		self->SetVar<LWOOBJID>(key, LWOOBJID_EMPTY);
		if (!bag || id == LWOOBJID_EMPTY) return;
		if (auto* prop = bag->FindItemById(id)) {
			prop->UnEquip();
			prop->SetCount(0, false, false);
		}
	};
	reclaim(u"loanLeft");
	reclaim(u"loanRight");

	// Only restore an empty hand. Players can switch gear during the smash animation.
	const auto restore = [&](const char* slot, const std::u16string& key) {
		const auto id = self->GetVar<LWOOBJID>(key);
		self->SetVar<LWOOBJID>(key, LWOOBJID_EMPTY);
		if (!inventory || id == LWOOBJID_EMPTY || inventory->GetEquippedItems().contains(slot)) return;
		if (auto* item = inventory->FindItemById(id)) item->Equip();
	};
	restore("special_l", u"oldItemLeft");
	restore("special_r", u"oldItemRight");
	if (player) GameMessages::SendNotifyClientObject(self->GetObjectID(), u"stopPlaying", 0, 0,
		player->GetObjectID(), "", UNASSIGNED_SYSTEM_ADDRESS);
}

void NsConcertInstrument::RepositionPlayer(Entity* self, Entity* player) {
	auto position = self->GetPosition();
	auto rotation = self->GetRotation();
	position.SetY(0.0f);

	switch (GetInstrumentLot(self)) {
	case Bass:
	case Guitar:
		position.SetX(position.GetX() + 5.0f);
		break;
	case Keyboard:
		position.SetX(position.GetX() - 0.45f);
		position.SetZ(position.GetZ() + 0.75f);
		rotation = QuatUtils::AxisAngle(position, -0.8f); // Slight rotation to make the animation sensible
		break;
	case Drum:
		position.SetZ(position.GetZ() - 0.5f);
		break;
	}

	GameMessages::SendTeleport(player->GetObjectID(), position, rotation, player->GetSystemAddress());
}

InstrumentLot NsConcertInstrument::GetInstrumentLot(Entity* self) {
	return static_cast<const InstrumentLot>(self->GetLOT());
}

// Static stuff needed for script execution

const std::map<InstrumentLot, std::u16string> NsConcertInstrument::animations{
	{ Guitar, u"guitar"},
	{ Bass, u"bass"},
	{ Keyboard, u"keyboard"},
	{ Drum, u"drums"}
};

const std::map<InstrumentLot, std::u16string> NsConcertInstrument::smashAnimations{
	{Guitar, u"guitar-smash"},
	{Bass, u"bass-smash"},
	{Keyboard, u"keyboard-smash"},
	{Drum, u"keyboard-smash"}
};

const std::map<InstrumentLot, float> NsConcertInstrument::instrumentSmashAnimationTime{
		{Guitar, 2.167f},
		{Bass, 1.167f},
		{Keyboard, 1.0f},
		{Drum, 1.0f}
};

const std::map<InstrumentLot, std::string> NsConcertInstrument::music{
	{Guitar, "Concert_Guitar"},
	{Bass, "Concert_Bass"},
	{Keyboard, "Concert_Keys"},
	{Drum, "Concert_Drums"},
};

const std::map<InstrumentLot, std::u16string> NsConcertInstrument::cinematics{
	{Guitar, u"Concert_Cam_G"},
	{Bass, u"Concert_Cam_B"},
	{Keyboard, u"Concert_Cam_K"},
	{Drum, u"Concert_Cam_D"},
};

const std::map<InstrumentLot, LOT> NsConcertInstrument::instrumentLotLeft{
	{Guitar, 4991},
	{Bass, 4992},
	{Keyboard, LOT_NULL},
	{Drum, 4995},
};

const std::map<InstrumentLot, LOT> NsConcertInstrument::instrumentLotRight{
	{Guitar, LOT_NULL},
	{Bass, LOT_NULL},
	{Keyboard, LOT_NULL},
	{Drum, 4996},
};

const std::map<InstrumentLot, bool> NsConcertInstrument::hideInstrumentOnPlay{
	{Guitar, true},
	{Bass, true},
	{Keyboard, false},
	{Drum, false},
};

const std::map<InstrumentLot, float> NsConcertInstrument::instrumentEquipTime{
	{Guitar, 1.033},
	{Bass, 0.75},
	{Keyboard, -1},
	{Drum, 0},
};

const std::map<InstrumentLot, uint32_t> NsConcertInstrument::achievementTaskID{
		{Guitar, 911},
		{Bass, 912},
		{Keyboard, 913},
		{Drum, 914},
};

const uint32_t NsConcertInstrument::instrumentImaginationCost = 2;

const float NsConcertInstrument::instrumentCostFrequency = 4.0f;

const float NsConcertInstrument::updateFrequency = 1.0f;

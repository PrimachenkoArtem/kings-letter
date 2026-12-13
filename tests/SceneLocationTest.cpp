#include "Scene.h"

#include <iostream>
#include <string>

namespace {

bool expectAction(const SceneBook& book, const char* sceneId, const char* actionId,
                 const char* nextSceneId) {
    const Scene* scene = book.find(sceneId);
    if (!scene) {
        std::cerr << "Missing scene " << sceneId << '\n';
        return false;
    }
    for (std::size_t i = 0; i < scene->actions.size(); ++i) {
        if (scene->actions[i].id == actionId) {
            if (scene->actions[i].next == nextSceneId) {
                return true;
            }
            std::cerr << "Unexpected destination for " << sceneId << ':' << actionId << '\n';
            return false;
        }
    }
    std::cerr << "Missing action " << sceneId << ':' << actionId << '\n';
    return false;
}

bool expectLocation(const SceneBook& book, const char* sceneId, const char* locationId) {
    const Scene* scene = book.find(sceneId);
    if (scene && scene->location == locationId) {
        return true;
    }
    std::cerr << "Unexpected location for " << sceneId << '\n';
    return false;
}

bool expectEnding(const SceneBook& book, const char* sceneId, const char* actionId,
                  const char* endingId) {
    const Scene* scene = book.find(sceneId);
    if (!scene) {
        std::cerr << "Missing scene " << sceneId << '\n';
        return false;
    }
    for (std::size_t i = 0; i < scene->actions.size(); ++i) {
        if (scene->actions[i].id == actionId) {
            if (scene->actions[i].ending == endingId) {
                return true;
            }
            std::cerr << "Unexpected ending for " << sceneId << ':' << actionId << '\n';
            return false;
        }
    }
    std::cerr << "Missing action " << sceneId << ':' << actionId << '\n';
    return false;
}

}  // namespace

int main() {
    SceneBook book;
    const std::string sceneData = std::string(GAME_DATA_DIR) + "/scenes/";
    if (!book.loadFromFile(sceneData + "hero.txt")) {
        std::cerr << "Could not load the first hero chapter.\n";
        return 1;
    }

    if (!expectLocation(book, "letter", "home")
        || !expectLocation(book, "clearing", "field")
        || !expectLocation(book, "castle_gate", "gates")
        || !expectLocation(book, "confront", "wizard")
        || !expectAction(book, "clearing", "look", "field_paths")
        || !expectAction(book, "field_paths", "to_gate", "castle_gate")
        || !expectAction(book, "castle_gate", "look", "gate_inspect")
        || !expectAction(book, "castle", "stairs", "stairs")
        || !expectAction(book, "confront", "attack", "attack_resolve")) {
        return 1;
    }
    if (book.find("forge_trail") || book.find("meet_frog")) {
        std::cerr << "Chapter 1 should not expose later location additions.\n";
        return 1;
    }

    const Scene* attack = book.find("attack_resolve");
    if (!attack || attack->type != "ending_gate") {
        std::cerr << "The attack scene must resolve to the chapter ending.\n";
        return 1;
    }

    SceneBook peacefulChapter;
    if (!peacefulChapter.loadFromFile(sceneData + "hero7b.txt")
        || !expectAction(peacefulChapter, "wizard_room_captured", "attack",
                         "exhausted_attack")
        || !expectAction(peacefulChapter, "exhausted_attack", "next", "wake_up")
        || !expectAction(peacefulChapter, "wake_up", "next", "wizard_dialogue")
        || !expectAction(peacefulChapter, "wizard_dialogue", "befriend", "tell_truth")
        || !expectAction(peacefulChapter, "wizard_dialogue", "betray", "lie")) {
        return 1;
    }

    const Scene* friendship = peacefulChapter.find("tell_truth");
    const Scene* betrayal = peacefulChapter.find("attack_again");
    if (!friendship || friendship->actions.empty()
        || friendship->actions[0].ending != "ending_friendship"
        || !betrayal || betrayal->actions.empty()
        || betrayal->actions[0].ending != "ending_dungeon") {
        std::cerr << "The peaceful route must retain its friendship and dungeon endings.\n";
        return 1;
    }

    SceneBook hero3;
    if (!hero3.loadFromFile(sceneData + "hero3.txt")
        || !expectLocation(hero3, "village", "home")
        || !expectLocation(hero3, "clearing3", "field")
        || !expectAction(hero3, "clearing3", "look", "field_paths")
        || !expectAction(hero3, "field_paths", "to_forge", "forge1")
        || !expectAction(hero3, "forge_pay", "pay_armor", "field_paths")
        || !expectLocation(hero3, "castle_gate3", "gates")
        || !expectAction(hero3, "castle3", "stairs", "corridor3")
        || !expectLocation(hero3, "mordred", "wizard")
        || !expectAction(hero3, "mordred", "attack", "mordred_resolve")) {
        return 1;
    }
    if (hero3.find("meet_frog")) {
        std::cerr << "The frog should first appear in chapter 5.\n";
        return 1;
    }

    SceneBook hero5;
    if (!hero5.loadFromFile(sceneData + "hero5.txt")
        || !expectLocation(hero5, "village", "home")
        || !expectLocation(hero5, "meadow", "field")
        || !expectAction(hero5, "meadow", "look", "field_paths")
        || !expectAction(hero5, "field_paths", "to_forge", "forge1")
        || !expectAction(hero5, "castle_gate", "look", "meet_frog")
        || !expectLocation(hero5, "meet_frog", "frog")
        || !expectAction(hero5, "castle", "stairs", "corridor")
        || !expectAction(hero5, "wizard_room_fresh", "attack", "wizard_attack")) {
        return 1;
    }

    SceneBook hero7Battle;
    if (!hero7Battle.loadFromFile(sceneData + "hero7a.txt")
        || !expectLocation(hero7Battle, "village", "home")
        || !expectLocation(hero7Battle, "meadow", "field")
        || !expectAction(hero7Battle, "meadow", "look", "field_paths")
        || !expectAction(hero7Battle, "field_paths", "to_forge", "forge1")
        || !expectLocation(hero7Battle, "castle_gate", "gates")
        || !expectAction(hero7Battle, "castle_gate", "look", "meet_frog")
        || !expectLocation(hero7Battle, "meet_frog", "frog")
        || !expectAction(hero7Battle, "castle", "look", "castle_inspect")
        || !expectAction(hero7Battle, "wizard_room_fresh", "attack", "wizard_attack")) {
        return 1;
    }
    if (!expectAction(hero7Battle, "battle_round1", "parry1", "battle_round2")
        || !expectAction(hero7Battle, "battle_round2", "atk2", "battle_round3")
        || !expectAction(hero7Battle, "battle_round3", "atk3", "battle_round4")
        || !expectAction(hero7Battle, "battle_round4", "parry4", "battle_round5")
        || !expectAction(hero7Battle, "battle_round5", "atk5", "final_blow7")
        || !expectEnding(hero7Battle, "final_blow7", "crystal", "ending_victory")
        || !expectEnding(hero7Battle, "final_blow7", "kill", "ending_mordred_killed")) {
        return 1;
    }
    if (!expectLocation(peacefulChapter, "village", "home")
        || !expectLocation(peacefulChapter, "meadow", "field")
        || !expectAction(peacefulChapter, "meadow", "look", "field_paths")
        || !expectAction(peacefulChapter, "field_paths", "to_forge", "forge1")
        || !expectLocation(peacefulChapter, "castle_gate", "gates")
        || !expectLocation(peacefulChapter, "meet_frog", "frog")
        || !expectLocation(peacefulChapter, "castle", "castle")
        || !expectAction(peacefulChapter, "castle", "look", "castle_inspect")
        || !expectLocation(peacefulChapter, "stairs", "stairs")
        || !expectLocation(peacefulChapter, "wizard_room_captured", "wizard")
        || !expectAction(peacefulChapter, "castle_gate", "fight", "fight_orcs")) {
        return 1;
    }

    SceneBook wizard2;
    if (!wizard2.loadFromFile(sceneData + "villain.txt")
        || !expectLocation(wizard2, "study", "wizard_study")
        || !expectAction(wizard2, "study", "descend", "wizard_stairs_down")
        || !expectAction(wizard2, "wizard_stairs_down", "next", "hall")
        || !expectLocation(wizard2, "hall", "wizard_hall")
        || !expectAction(wizard2, "hall", "look", "messengers")
        || !expectAction(wizard2, "messengers", "upstairs", "wizard_stairs_up")
        || !expectAction(wizard2, "wizard_stairs_up", "next", "office_return")
        || !expectAction(wizard2, "study", "set_traps", "intrusion")
        || !expectAction(wizard2, "office_return", "back", "study")
        || !expectAction(wizard2, "hall", "exit", "courtyard")
        || !expectAction(wizard2, "hall", "rooms", "rooms")
        || !expectLocation(wizard2, "basement", "wizard_basement")) {
        return 1;
    }

    SceneBook wizard4;
    if (!wizard4.loadFromFile(sceneData + "villain4.txt")
        || !expectLocation(wizard4, "office2", "wizard_study")
        || !expectAction(wizard4, "office2", "descend", "wizard_stairs_down")
        || !expectLocation(wizard4, "hall", "wizard_hall")
        || !expectAction(wizard4, "wizard_stairs_down", "next", "hall")
        || !expectAction(wizard4, "hall", "upstairs", "wizard_stairs_up")
        || !expectAction(wizard4, "wizard_stairs_up", "next", "office2")
        || !expectLocation(wizard4, "courtyard", "wizard_exit")
        || !expectLocation(wizard4, "alchemy", "wizard_alchemy")
        || !expectLocation(wizard4, "library", "wizard_library")) {
        return 1;
    }

    SceneBook wizard6;
    if (!wizard6.loadFromFile(sceneData + "villain6.txt")
        || !expectLocation(wizard6, "office3", "wizard_study")
        || !expectAction(wizard6, "office3", "descend", "wizard_stairs_down")
        || !expectAction(wizard6, "wizard_stairs_down", "next", "hall")
        || !expectAction(wizard6, "hall", "upstairs", "wizard_stairs_up")
        || !expectAction(wizard6, "wizard_stairs_up", "next", "office3")
        || !expectLocation(wizard6, "library", "wizard_library")
        || !expectLocation(wizard6, "basement", "wizard_basement")
        || !expectAction(wizard6, "library", "to_base", "basement_gate")) {
        return 1;
    }

    if (!expectEnding(hero5, "wizard_room_tired", "attack", "exhausted")) {
        return 1;
    }
    return 0;
}

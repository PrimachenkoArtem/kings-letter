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

bool expectActionCount(const SceneBook& book, const char* sceneId, std::size_t count) {
    const Scene* scene = book.find(sceneId);
    if (!scene || scene->actions.size() != count) {
        std::cerr << "Unexpected action count for " << sceneId << '\n';
        return false;
    }
    return true;
}

bool expectActionLabel(const SceneBook& book, const char* sceneId, const char* actionId,
                       const char* label) {
    const Scene* scene = book.find(sceneId);
    if (!scene) {
        std::cerr << "Missing scene " << sceneId << '\n';
        return false;
    }
    for (std::size_t i = 0; i < scene->actions.size(); ++i) {
        if (scene->actions[i].id == actionId) {
            if (scene->actions[i].label == label) {
                return true;
            }
            std::cerr << "Unexpected label for " << sceneId << ':' << actionId << '\n';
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
        || !expectAction(book, "letter", "next", "choose_weapon")
        || !expectAction(book, "choose_weapon", "look", "home_search")
        || !expectAction(book, "choose_weapon", "leave", "clearing")
        || !expectEnding(book, "choose_weapon", "surrender", "sleep")
        || !expectAction(book, "home_search", "take_sword", "clearing")
        || !expectAction(book, "home_search", "leave_home", "clearing")
        || !expectActionCount(book, "home_search", 2)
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
        || !expectActionCount(hero7Battle, "castle_gate", 1)
        || !expectAction(hero7Battle, "castle_gate", "enter", "wizard_room_fresh")
        || !expectLocation(hero7Battle, "wizard_room_fresh", "gates")
        || !expectAction(hero7Battle, "wizard_room_fresh", "attack", "wizard_attack")
        || !expectLocation(hero7Battle, "battle_field", "gates")
        || !expectAction(hero7Battle, "battle_field", "next", "battle_round1")) {
        return 1;
    }
    if (hero7Battle.find("fight_orcs") || hero7Battle.find("orcs_defeated")
        || hero7Battle.find("meet_frog") || hero7Battle.find("window_entry")
        || hero7Battle.find("castle") || hero7Battle.find("corridor")
        || hero7Battle.find("stairs")) {
        std::cerr << "Chapter 7A should keep the final battle outside the castle.\n";
        return 1;
    }
    if (!expectLocation(hero7Battle, "battle_round1", "gates")
        || !expectLocation(hero7Battle, "battle_round2", "gates")
        || !expectLocation(hero7Battle, "battle_round3", "gates")
        || !expectLocation(hero7Battle, "battle_round4", "gates")
        || !expectLocation(hero7Battle, "battle_round5", "gates")
        || !expectLocation(hero7Battle, "final_blow7", "gates")
        || !expectAction(hero7Battle, "battle_round1", "parry1", "battle_round2")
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
        || !expectEnding(wizard2, "study", "resist", "wizard_win")
        || !expectEnding(wizard2, "study", "talk", "wizard_lose")
        || !expectActionCount(wizard2, "study", 2)
        || !expectLocation(wizard2, "study", "wizard_study")) {
        return 1;
    }
    if (wizard2.find("intrusion") || wizard2.find("rooms")
        || wizard2.find("wizard_stairs_down") || wizard2.find("wizard_stairs_up")) {
        std::cerr << "Chapter 2 should have only the two choices in the wizard's room.\n";
        return 1;
    }

    SceneBook wizard4;
    if (!wizard4.loadFromFile(sceneData + "villain4.txt")
        || !expectLocation(wizard4, "office2", "wizard_study")
        || !expectAction(wizard4, "office2", "look_window", "window_view")
        || !expectEnding(wizard4, "office2", "stay", "paranoia")
        || !expectAction(wizard4, "window_view", "next", "office_actions")
        || !expectAction(wizard4, "office_actions", "look_around", "office_objects")
        || !expectAction(wizard4, "office_actions", "descend", "wizard_stairs_down")
        || !expectAction(wizard4, "office_actions", "ignore", "finish_preparation")
        || !expectActionLabel(wizard4, "office_actions", "ignore", "Достаточно")
        || !expectActionCount(wizard4, "office_actions", 3)
        || !expectAction(wizard4, "office_actions_returned", "look_around", "office_objects")
        || !expectAction(wizard4, "office_actions_returned", "descend", "wizard_stairs_down")
        || !expectAction(wizard4, "office_actions_returned", "ignore", "finish_preparation")
        || !expectActionLabel(wizard4, "office_actions_returned", "ignore", "Достаточно")
        || !expectActionCount(wizard4, "office_actions_returned", 3)
        || !expectAction(wizard4, "office_objects", "picture", "portrait")
        || !expectAction(wizard4, "office_objects", "phone_book", "phone_book")
        || !expectAction(wizard4, "office_objects", "magophone", "magophone")
        || !expectAction(wizard4, "office_objects", "back", "office_actions_returned")
        || !expectAction(wizard4, "portrait", "next", "office_objects")
        || !expectAction(wizard4, "phone_book", "next", "office_objects")
        || !expectAction(wizard4, "magophone", "dial_number", "office_objects")
        || !expectAction(wizard4, "orc_call_2", "call_orcs", "orc_call_3")
        || !expectAction(wizard4, "orc_call_3", "next", "office_actions_returned")
        || !expectAction(wizard4, "wizard_stairs_down", "next", "hall")
        || !expectLocation(wizard4, "hall", "wizard_hall")
        || !expectAction(wizard4, "hall", "basement", "basement")
        || !expectAction(wizard4, "hall", "upstairs", "wizard_stairs_up")
        || !expectAction(wizard4, "wizard_stairs_up", "next", "office_actions_returned")
        || !expectActionCount(wizard4, "wizard_stairs_up", 1)
        || !expectEnding(wizard4, "library", "read", "paranoia")
        || !expectActionCount(wizard4, "hall", 4)) {
        return 1;
    }
    const Scene* phoneBook = wizard4.find("phone_book");
    const Scene* orcGate = wizard4.find("finish_preparation");
    if (!phoneBook || phoneBook->text.find("1111") == std::string::npos
        || phoneBook->text.find("2222") == std::string::npos
        || phoneBook->text.find("2223") == std::string::npos
        || phoneBook->text.find("Король — номера нет") == std::string::npos
        || !orcGate || orcGate->type != "gate_orcs"
        || orcGate->fail_ending != "too_confident"
        || orcGate->win_ending != "orc_bodyguards") {
        std::cerr << "Chapter 4 should list the phone numbers and finish by checking the orcs.\n";
        return 1;
    }

    SceneBook wizard6;
    if (!wizard6.loadFromFile(sceneData + "villain6.txt")
        || !expectLocation(wizard6, "office3", "wizard_study")
        || !expectAction(wizard6, "office3", "look_window", "window_view")
        || !expectAction(wizard6, "window_view", "next", "office_actions_gate")
        || !expectAction(wizard6, "office_actions", "look_around", "office_objects")
        || !expectAction(wizard6, "office_actions", "descend", "wizard_stairs_down")
        || !expectActionCount(wizard6, "office_actions", 2)
        || !expectAction(wizard6, "office_actions_ready", "look_around", "office_objects")
        || !expectAction(wizard6, "office_actions_ready", "descend", "wizard_stairs_down")
        || !expectEnding(wizard6, "office_actions_ready", "sit", "ending_stay")
        || !expectActionCount(wizard6, "office_actions_ready", 3)
        || !expectAction(wizard6, "alchemy", "close_window", "window_closed")
        || !expectActionCount(wizard6, "office_objects", 4)
        || !expectAction(wizard6, "window_closed", "close", "office_actions_gate")
        || !expectAction(wizard6, "magophone", "dial_number", "office_actions_gate")
        || !expectAction(wizard6, "orc_call_3", "next", "office_actions_gate")
        || !expectAction(wizard6, "phone_no_answer", "next", "office_actions_gate")
        || !expectAction(wizard6, "wizard_stairs_down", "next", "hall_gate")
        || !expectLocation(wizard6, "library", "wizard_library")
        || !expectLocation(wizard6, "basement", "wizard_basement")
        || !expectAction(wizard6, "library", "book1", "library_book1")
        || !expectAction(wizard6, "library", "book2", "library_book2")
        || !expectAction(wizard6, "library", "book3", "library_book3")
        || !expectAction(wizard6, "library_book1", "next", "library")
        || !expectAction(wizard6, "library_book2", "next", "library")
        || !expectAction(wizard6, "library_book3", "next", "library")
        || !expectAction(wizard6, "basement", "read_book", "read_basement_book")
        || !expectAction(wizard6, "read_basement_book", "next", "hall_gate")
        || !expectEnding(wizard6, "hall_ready", "meet", "ending_battle")) {
        return 1;
    }
    const Scene* sitGate = wizard6.find("office_actions_gate");
    if (!sitGate || sitGate->type != "gate_sit"
        || sitGate->ok_next != "office_actions_ready"
        || sitGate->fail_next != "office_actions") {
        std::cerr << "The chapter 6 sitting choice should require a closed window and orc guards.\n";
        return 1;
    }
    const Scene* booksGate = wizard6.find("hall_gate");
    const Scene* hall = wizard6.find("hall");
    if (!booksGate || booksGate->type != "gate_all_books"
        || booksGate->ok_next != "hall_ready" || booksGate->fail_next != "hall"
        || !hall || hall->actions.size() != 4) {
        std::cerr << "Chapter 6 should show the hero encounter only after all four books.\n";
        return 1;
    }
    for (std::size_t i = 0; i < hall->actions.size(); ++i) {
        if (hall->actions[i].id == "meet") {
            std::cerr << "The hero encounter must stay hidden until all four books are read.\n";
            return 1;
        }
    }

    if (!expectEnding(hero5, "wizard_room_tired", "attack", "exhausted")) {
        return 1;
    }
    return 0;
}

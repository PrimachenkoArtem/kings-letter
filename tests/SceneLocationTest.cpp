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
        || !expectLocation(book, "forge_trail", "forge_trail")
        || !expectLocation(book, "castle_gate", "gates")
        || !expectLocation(book, "confront", "wizard")
        || !expectAction(book, "clearing", "look", "field_paths")
        || !expectAction(book, "field_paths", "to_forge", "forge_trail")
        || !expectAction(book, "forge", "return", "field_paths")
        || !expectAction(book, "castle_gate", "look", "gate_inspect")
        || !expectAction(book, "castle", "stairs", "stairs")
        || !expectAction(book, "confront", "attack", "attack_resolve")) {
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
    return 0;
}

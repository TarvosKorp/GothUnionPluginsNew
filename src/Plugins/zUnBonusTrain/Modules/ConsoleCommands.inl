// BIT console commands.

static int ExecuteUnBonusTrainCommand(const zSTRING& input, zSTRING& message) {
    char operation[40] = {};
    char field[40] = {};
    int value = 0;
    const int parsed = std::sscanf(input.ToChar(), "BIT %39s %39s %d", operation, field, &value);
    if (parsed < 1 || _stricmp(input.ToChar(), "BIT") == 0)
        return 0;

    oCNpc* hero = player;
    if (_stricmp(operation, "getcharactervalues") == 0) {
        if (!hero) {
            message = "BIT: player is not available";
            return 1;
        }

        message =
            zSTRING("Str: ") + zSTRING(hero->aiscriptvars[81]) + " / " + zSTRING(hero->attribute[NPC_ATR_STRENGTH]) +
            "   Dex: " + zSTRING(hero->aiscriptvars[82]) + " / " + zSTRING(hero->attribute[NPC_ATR_DEXTERITY]) +
            "   Mana: " + zSTRING(hero->aiscriptvars[83]) + " / " + zSTRING(hero->attribute[NPC_ATR_MANAMAX]) +
            "\n1H: " + zSTRING(hero->aiscriptvars[84]) + "% / " + zSTRING(hero->hitChance[NPC_HITCHANCE_1H]) +
            "   2H: " + zSTRING(hero->aiscriptvars[85]) + "% / " + zSTRING(hero->hitChance[NPC_HITCHANCE_2H]) +
            "\nBow: " + zSTRING(hero->aiscriptvars[86]) + "% / " + zSTRING(hero->hitChance[NPC_HITCHANCE_BOW]) +
            "   Crossbow: " + zSTRING(hero->aiscriptvars[87]) + "% / " + zSTRING(hero->hitChance[NPC_HITCHANCE_CROSSBOW]);
        return 1;
    }

    if (_stricmp(operation, "setrealcharactervalue") == 0) {
        if (parsed < 3) {
            message = "Usage: BIT setrealcharactervalue (str|dex|mana|1h|2h|bow|xbow) <value>";
            return 1;
        }
        if (!hero) {
            message = "BIT: player is not available";
            return 1;
        }
        if (value < 0 || value > 1000) {
            message = "BIT: value must be between 0 and 1000";
            return 1;
        }

        if (_stricmp(field, "str") == 0) {
            hero->aiscriptvars[81] = value;
            message = zSTRING("Trained strength set to ") + zSTRING(value);
        } else if (_stricmp(field, "dex") == 0) {
            hero->aiscriptvars[82] = value;
            message = zSTRING("Trained dexterity set to ") + zSTRING(value);
        } else if (_stricmp(field, "mana") == 0) {
            hero->aiscriptvars[83] = value;
            message = zSTRING("Trained max mana set to ") + zSTRING(value);
        } else if (_stricmp(field, "1h") == 0) {
            hero->aiscriptvars[84] = value;
            message = zSTRING("Trained one-handed set to ") + zSTRING(value);
        } else if (_stricmp(field, "2h") == 0) {
            hero->aiscriptvars[85] = value;
            message = zSTRING("Trained two-handed set to ") + zSTRING(value);
        } else if (_stricmp(field, "bow") == 0) {
            hero->aiscriptvars[86] = value;
            message = zSTRING("Trained bow set to ") + zSTRING(value);
        } else if (_stricmp(field, "xbow") == 0) {
            hero->aiscriptvars[87] = value;
            message = zSTRING("Trained crossbow set to ") + zSTRING(value);
        } else {
            message = zSTRING("Unknown attribute or talent: ") + field;
        }
        return 1;
    }

    return 0;
}

using UnBonusTrainConsoleEvaluateFn = int(__fastcall*)(zCConsole*, void*, const zSTRING&);

static int __fastcall Hook_zCConsole_Evaluate_UnBonusTrain(
    zCConsole* self, void* edx, const zSTRING& input);

static auto s_hookUnBonusTrainConsoleEvaluate =
    Union::CreateHook(SIGNATURE_OF(&zCConsole::Evaluate),
        &Hook_zCConsole_Evaluate_UnBonusTrain, Union::HookType::Hook_Detours);

static int __fastcall Hook_zCConsole_Evaluate_UnBonusTrain(
    zCConsole* self, void* edx, const zSTRING& input) {
    if (self && std::strncmp(input.ToChar(), "BIT ", 4) == 0) {
        zSTRING message;
        if (ExecuteUnBonusTrainCommand(input, message)) {
            UnBonusTrainPrint(message);
            self->instr.Clear();
            return 1;
        }
    }

    return ((UnBonusTrainConsoleEvaluateFn)s_hookUnBonusTrainConsoleEvaluate)(self, edx, input);
}

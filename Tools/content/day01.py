"""Day 1 authoring source. Run Tools/content/build.py to emit the runtime JSON.

Lines are (key, speaker, beat, text[, kind, source, extra]).
kind: original (invented for this adaptation) | paraphrase (restates a cited passage).
Nothing here is presented as a translated verse.
"""

CHAPTER = {
    "id": "D01", "order": 10, "day": 1, "titleKey": "D01.Title", "timeBlock": "dawn-to-dusk",
    "perspective": "arjuna", "map": "Kurukshetra_PandavaCamp+Field_West", "lighting": "D01_PinkDawn_to_CopperDusk",
    "uniqueRule": "A standard becomes a person, and a person becomes kin: recognition teaches the field.",
    "startBeat": "D01.Knot", "next": "D02",
    "sourceLedger": ["BG.1.21", "BG.1.24", "BG.1.26", "BG.1.28", "BG.2.7", "BG.2.11", "BG.2.47", "BhP.D01.Uttara", "BhP.D01.Shveta",
                     "INV.RedThread", "INV.Gesture", "INV.Ila", "INV.BrokenLine"],
    "beats": [
        {"id": "D01.Knot", "objective": "D01.Knot.Obj", "verbs": ["walk", "look", "speak"], "saveAnchor": "D01.Camp.Dawn",
         "fallback": "D01.Knot.Fallback",
         "completions": [
             {"id": "promise_tune", "next": "D01.Yard",
              "writes": {"facts": ["D01.Met.Ila", "D01.Know.VasuTune"], "set": {"D01.Remembered": "tune"},
                         "promises": [{"id": "Promise.Bells", "op": "accept", "knownBy": ["ila"]}]}},
             {"id": "promise_face", "next": "D01.Yard",
              "writes": {"facts": ["D01.Met.Ila", "D01.Know.VasuFace"], "set": {"D01.Remembered": "face"},
                         "promises": [{"id": "Promise.Bells", "op": "accept", "knownBy": ["ila"]}]}},
             {"id": "no_promise", "next": "D01.Yard", "writes": {"facts": ["D01.Met.Ila"], "set": {"D01.Remembered": "none"}}}]},

        {"id": "D01.Yard", "objective": "D01.Yard.Obj", "verbs": ["brace", "evade"], "fallback": "D01.Yard.Fallback",
         "completions": [
             {"id": "practised", "next": "D01.Board", "writes": {"facts": ["D01.Yard.Practised"], "learn": ["brace", "evade"]}},
             {"id": "walked_on", "optional": True, "next": "D01.Board", "writes": {}}]},

        {"id": "D01.Board", "objective": "D01.Board.Obj", "verbs": ["board"], "saveAnchor": "D01.Chariot.Boarded",
         "completions": [{"id": "boarded", "next": "D01.Alongside", "writes": {"facts": ["D01.Boarded"], "learn": ["board"]}}]},

        {"id": "D01.Alongside", "objective": "D01.Alongside.Obj", "verbs": ["call.alongside"], "fallback": "D01.Alongside.Fallback",
         "completions": [
             {"id": "alongside_bhima", "next": "D01.Between",
              "writes": {"set": {"D01.FirstStandard": "bhima"}, "learn": ["call.alongside"], "recognise": {"arjuna": ["bhima"]}}},
             {"id": "alongside_yudhishthira", "next": "D01.Between",
              "writes": {"set": {"D01.FirstStandard": "yudhishthira"}, "learn": ["call.alongside"], "recognise": {"arjuna": ["yudhishthira"]}}}]},

        {"id": "D01.Between", "objective": "D01.Between.Obj", "verbs": ["look", "recognise"], "saveAnchor": "D01.Between.Armies",
         "fallback": "D01.Between.Fallback",
         "completions": [
             {"id": "saw_elders", "next": "D01.Memory",
              "writes": {"facts": ["D01.Recognised.Bhishma", "D01.Recognised.Drona"], "learn": ["recognise"],
                         "recognise": {"arjuna": ["bhishma", "drona"]}}},
             {"id": "saw_many", "optional": True, "next": "D01.Memory",
              "writes": {"facts": ["D01.Recognised.Bhishma", "D01.Recognised.Drona", "D01.Recognised.Wider"], "learn": ["recognise"],
                         "recognise": {"arjuna": ["bhishma", "drona", "kripa", "shalya"]}}}]},

        {"id": "D01.Memory", "objective": "", "verbs": ["walk", "look"], "skip": "summarised", "skipSummary": "D01.Memory.Skip",
         "completions": [
             {"id": "remembered", "next": "D01.Crisis", "writes": {"facts": ["Know.Gesture.Bhishma", "D01.Memory.Played"]}},
             {"id": "summarised", "next": "D01.Crisis", "writes": {"facts": ["Know.Gesture.Bhishma"]}}]},

        {"id": "D01.Crisis", "objective": "", "verbs": ["look"],
         "completions": [
             {"id": "rested_on_krishna", "next": "D01.Question", "writes": {"set": {"D01.Gaze": "krishna"}}},
             {"id": "turned_to_field", "next": "D01.Question", "writes": {"set": {"D01.Gaze": "field"}}}]},

        {"id": "D01.Question", "objective": "D01.Question.Obj", "verbs": ["speak"], "saveAnchor": "D01.Conversation",
         "completions": [
             {"id": "ask_grief", "next": "D01.Teaching", "writes": {"set": {"D01.Question": "grief"}}},
             {"id": "ask_ruin", "next": "D01.Teaching", "writes": {"set": {"D01.Question": "ruin"}}},
             {"id": "ask_guidance", "next": "D01.Teaching", "writes": {"set": {"D01.Question": "guidance"}}}]},

        {"id": "D01.Teaching", "objective": "", "verbs": ["listen"], "skip": "heard_concise", "skipSummary": "D01.Teaching.Skip",
         "completions": [
             {"id": "heard_full", "next": "D01.Vastness", "writes": {"facts": ["D01.Teaching.Heard"], "set": {"D01.Listening": "full"}}},
             {"id": "heard_concise", "next": "D01.Vastness", "writes": {"facts": ["D01.Teaching.Heard"], "set": {"D01.Listening": "concise"}}}]},

        # Portrayal review of the cosmic form is unresolved: the internal build shows Arjuna's reaction only.
        {"id": "D01.Vastness", "objective": "", "verbs": ["look"], "placeholder": True,
         "completions": [{"id": "held", "next": "D01.Conches", "writes": {"facts": ["D01.Resolved.ToFight"]}}]},

        {"id": "D01.Conches", "objective": "D01.Conches.Obj", "verbs": ["call.alongside", "brace"], "saveAnchor": "D01.Battle.Joined",
         "completions": [{"id": "joined", "next": "D01.BrokenLine", "writes": {"facts": ["D01.Battle.Joined"], "learn": ["brace", "evade"]}}]},

        {"id": "D01.BrokenLine", "objective": "D01.BrokenLine.Obj", "verbs": ["call.around", "recognise", "dismount"],
         "saveAnchor": "D01.BrokenLine", "fallback": "D01.BrokenLine.Fallback",
         "completions": [
             # Arjuna carries Mitra through the grove; the errand to Vasu goes with Dhruva if there is one.
             {"id": "carry_entrust", "requires": {"promise": "Promise.Bells", "is": "Accepted"}, "next": "D01.Grove",
              "writes": {"facts": ["D01.Chose.Mitra"], "set": {"D01.Route": "grove"}, "learn": ["dismount", "carry"],
                         "promises": [{"id": "Promise.Bells", "op": "entrust", "holder": "dhruva", "witnesses": ["krishna"]}]}},
             {"id": "carry_only", "next": "D01.Grove",
              "writes": {"facts": ["D01.Chose.Mitra"], "set": {"D01.Route": "grove"}, "learn": ["dismount", "carry"]}},
             # Arjuna follows the dry channel to Vasu's company; Dhruva goes to Mitra.
             {"id": "follow_channel", "next": "D01.Channel",
              "writes": {"facts": ["D01.Chose.Company"], "set": {"D01.Route": "channel"}, "learn": ["dismount"]}}]},

        {"id": "D01.Grove", "objective": "D01.Grove.Obj", "verbs": ["carry", "brace", "evade", "stillness"], "saveAnchor": "D01.Grove.Edge",
         "skip": "through_struggling", "skipSummary": "D01.Encounter.Skip", "fallback": "D01.Grove.Fallback",
         "completions": [
             {"id": "through_clean", "next": "D01.Reconnect",
              "writes": {"facts": ["D01.Mitra.Carried", "D01.Encounter.Clean"], "learn": ["stillness"],
                         "roll": [{"id": "mitra", "status": "present", "testimony": "Roll.Mitra.CarriedByArjuna"}]}},
             {"id": "through_struggling", "next": "D01.Reconnect",
              "writes": {"facts": ["D01.Mitra.Carried"],
                         "roll": [{"id": "mitra", "status": "present", "testimony": "Roll.Mitra.CarriedByArjuna"}]}}]},

        {"id": "D01.Channel", "objective": "D01.Channel.Obj", "verbs": ["brace", "evade", "stillness", "recognise"],
         "saveAnchor": "D01.Channel.Mouth", "skip": "reached_struggling", "skipSummary": "D01.Encounter.Skip", "fallback": "D01.Channel.Fallback",
         "completions": [
             {"id": "reached_clean", "next": "D01.Reconnect",
              "writes": {"facts": ["D01.Vasu.Met", "D01.Encounter.Clean"], "learn": ["stillness"],
                         "roll": [{"id": "vasu", "status": "wounded", "testimony": "Roll.Vasu.SeenByArjuna"},
                                  {"id": "mitra", "status": "present", "testimony": "Roll.Mitra.CarriedByDhruva"}]}},
             {"id": "reached_struggling", "next": "D01.Reconnect",
              "writes": {"facts": ["D01.Vasu.Met"],
                         "roll": [{"id": "vasu", "status": "wounded", "testimony": "Roll.Vasu.SeenByArjuna"},
                                  {"id": "mitra", "status": "present", "testimony": "Roll.Mitra.CarriedByDhruva"}]}}]},

        {"id": "D01.Reconnect", "objective": "D01.Reconnect.Obj", "verbs": ["call.back", "board"], "saveAnchor": "D01.Reconnect",
         "fixedFacts": ["Fixed.D01.UttaraFalls", "Fixed.D01.ShvetaFalls"],
         "completions": [
             {"id": "dhruva_returns", "requires": {"promise": "Promise.Bells", "is": "Entrusted"}, "next": "D01.Roll",
              "writes": {"facts": ["D01.Dhruva.BroughtBell"], "roll": [{"id": "vasu", "status": "unknown", "testimony": "Roll.Vasu.BellOnly"}]}},
             {"id": "rode_back", "requires": {"not": {"promise": "Promise.Bells", "is": "Entrusted"}}, "next": "D01.Roll", "writes": {}}]},

        {"id": "D01.Roll", "objective": "D01.Roll.Obj", "verbs": ["walk", "speak"], "saveAnchor": "D01.Camp.Dusk",
         "completions": [
             {"id": "spoke_truth", "requires": {"all": ["D01.Vasu.Met", {"promise": "Promise.Bells", "is": "Accepted"}]}, "next": "@end",
              "writes": {"facts": ["D01.Roll.Answered"], "set": {"D01.RollAnswer": "spoken", "Ila.Regard": "trusts"},
                         "promises": [{"id": "Promise.Bells", "op": "fulfil", "method": "personally", "witnesses": ["ila", "vasu"]}]}},
             {"id": "saw_him_unasked", "requires": {"all": ["D01.Vasu.Met", {"not": {"promise": "Promise.Bells", "is": "Accepted"}}]}, "next": "@end",
              "writes": {"facts": ["D01.Roll.Answered"], "set": {"D01.RollAnswer": "spoken", "Ila.Regard": "surprised"}}},
             {"id": "delegated", "requires": "D01.Dhruva.BroughtBell", "next": "@end",
              "writes": {"facts": ["D01.Roll.Answered"], "set": {"D01.RollAnswer": "delegated", "Ila.Regard": "waits"},
                         "promises": [{"id": "Promise.Bells", "op": "defer", "method": "through Dhruva", "witnesses": ["ila", "dhruva"]}]}},
             {"id": "uncertain", "requires": {"not": "D01.Vasu.Met"}, "next": "@end",
              "writes": {"facts": ["D01.Roll.Answered"], "set": {"D01.RollAnswer": "uncertain", "Ila.Regard": "waits"}}},
             {"id": "silent", "next": "@end", "writes": {"set": {"D01.RollAnswer": "silent", "Ila.Regard": "guarded"}}}]},
    ],
}

O, P = "original", "paraphrase"
LINES = [
    # --- A knot -------------------------------------------------------------
    ("D01.Knot.Ila.01", "ila", "D01.Knot", "It's the thread, not the bell. The bell is fine."),
    ("D01.Knot.Arjuna.01", "arjuna", "D01.Knot", "You are losing to a thread."),
    ("D01.Knot.Ila.02", "ila", "D01.Knot", "I am losing slowly. That's different."),
    ("D01.Knot.Ila.03", "ila", "D01.Knot", "My brother tied these. Vasu. He rides with the Matsya horse, on the left, where the ground drops."),
    ("D01.Knot.Ila.04", "ila", "D01.Knot", "If you see my brother, ask him how many bells he tied on that horse."),
    ("D01.Knot.Arjuna.02", "arjuna", "D01.Knot", "You could count them from here."),
    ("D01.Knot.Ila.05", "ila", "D01.Knot", "I know. I want him to know I asked."),
    ("D01.Knot.Choice.Tune", "arjuna", "D01.Knot", "How does he call his horse?"),
    ("D01.Knot.Ila.Tune", "ila", "D01.Knot", "Three notes. The last one falls. He says the horse wrote it."),
    ("D01.Knot.Choice.Face", "arjuna", "D01.Knot", "How will I know him?"),
    ("D01.Knot.Ila.Face", "ila", "D01.Knot", "He wraps the rein twice round his left hand. Everyone tells him not to."),
    ("D01.Knot.Choice.Promise", "arjuna", "D01.Knot", "I will ask him."),
    ("D01.Knot.Ila.Promise", "ila", "D01.Knot", "Then I'll write that down too. Arjuna, one question, owed."),
    ("D01.Knot.Choice.NoPromise", "arjuna", "D01.Knot", "I cannot promise where the day will take me."),
    ("D01.Knot.Ila.NoPromise", "ila", "D01.Knot", "No. Nobody can. Mind the rope there."),
    # --- Practice yard -------------------------------------------------------
    ("D01.Yard.Nakula.01", "nakula", "D01.Yard", "Again. You saw his shoulder go before the staff did."),
    ("D01.Yard.Nakula.02", "nakula", "D01.Yard", "Brother. Show them it is not a trick."),
    ("D01.Yard.Nakula.03", "nakula", "D01.Yard", "There. He waited. That is all of it."),
    # --- Climb aboard --------------------------------------------------------
    ("D01.Board.Krishna.01", "krishna", "D01.Board", "They have been listening for your step since before light. This one especially."),
    ("D01.Board.Arjuna.01", "arjuna", "D01.Board", "He is listening for the grain sack."),
    ("D01.Board.Krishna.02", "krishna", "D01.Board", "He can want two things."),
    ("D01.Alongside.Arjuna.Bhima", "arjuna", "D01.Alongside", "Bring us alongside Bhima's standard."),
    ("D01.Alongside.Arjuna.Yudhishthira", "arjuna", "D01.Alongside", "Bring us alongside the king."),
    ("D01.Alongside.Krishna.Ack", "krishna", "D01.Alongside", "Alongside. Hold the rail through the turn."),
    ("D01.Alongside.Krishna.Defer", "krishna", "D01.Alongside", "When the carts have crossed. I will not drive through a kitchen."),
    ("D01.Alongside.Bhima.01", "bhima", "D01.Alongside", "You're late. I have already eaten for both of us."),
    ("D01.Alongside.Yudhishthira.01", "yudhishthira", "D01.Alongside", "Look at them all, Arjuna. I keep counting, and then I stop."),
    # --- Between the armies ---------------------------------------------------
    ("D01.Between.Arjuna.01", "arjuna", "D01.Between", "Krishna. Take the chariot out between the two armies. I want to see who has come to fight.", P, "BG 1.21-1.22"),
    ("D01.Between.Krishna.01", "krishna", "D01.Between", "Then look, Partha. These are the Kurus, gathered.", P, "BG 1.24-1.25"),
    ("D01.Between.Arjuna.Bhishma", "arjuna", "D01.Between", "Grandfather."),
    ("D01.Between.Arjuna.Drona", "arjuna", "D01.Between", "He has not changed how he stands. Feet first, then the bow."),
    ("D01.Between.Arjuna.Kripa", "arjuna", "D01.Between", "Kripa. He taught us before anyone thought we were worth teaching."),
    ("D01.Between.Arjuna.Shalya", "arjuna", "D01.Between", "My uncle. On that side."),
    # --- Memory ---------------------------------------------------------------
    ("D01.Memory.Child.01", "arjuna_child", "D01.Memory", "It went past the mark. But it went straight. Does straight count?"),
    ("D01.Memory.Bhishma.01", "bhishma", "D01.Memory", "Finish what you were saying first. Then I will tell you."),
    ("D01.Memory.Child.02", "arjuna_child", "D01.Memory", "I had finished."),
    ("D01.Memory.Bhishma.02", "bhishma", "D01.Memory", "You had not. You were going to say that Bhima laughed."),
    # --- Crisis ---------------------------------------------------------------
    ("D01.Crisis.Arjuna.01", "arjuna", "D01.Crisis", "My hands are not holding. The bow is slipping, Krishna. My skin is burning and I cannot stand.", P, "BG 1.28-1.30"),
    ("D01.Crisis.Krishna.Seen", "krishna", "D01.Crisis", "Sit. I have the reins."),
    # --- The question ---------------------------------------------------------
    ("D01.Question.Grief", "arjuna", "D01.Question", "How do I raise a weapon against Bhishma? Against Drona? They are owed my reverence.", P, "BG 2.4"),
    ("D01.Question.Ruin", "arjuna", "D01.Question", "When a family is destroyed, what holds it together is destroyed with it. Who answers for that?", P, "BG 1.38-1.40"),
    ("D01.Question.Guidance", "arjuna", "D01.Question", "I cannot see what is right. I am your student. Tell me plainly.", P, "BG 2.7"),
    # --- The teaching (paraphrase with citations; never shown as verse) -------
    ("D01.Teaching.Krishna.Grief", "krishna", "D01.Teaching", "You speak like a wise man, and you mourn where the wise do not mourn. Not for the living, and not for the dead.", P, "BG 2.11"),
    ("D01.Teaching.Krishna.Abides", "krishna", "D01.Teaching", "There was no time when I was not, or you, or these kings. There will be no time when we cease to be.", P, "BG 2.12"),
    ("D01.Teaching.Krishna.Ruin", "krishna", "D01.Teaching", "You are counting what the act will bring you, loss and blame and kingdom. Set the counting down and look at what is yours to do.", P, "BG 2.31-2.38"),
    ("D01.Teaching.Krishna.Guidance", "krishna", "D01.Teaching", "Then hear it as a student. What you grieve over is not what it appears to be, and what is asked of you is not what you fear.", P, "BG 2.7, 2.11"),
    ("D01.Teaching.Krishna.Action", "krishna", "D01.Teaching", "The act is yours. Its fruit never was. Do not act for the fruit, and do not hide in refusing to act.", P, "BG 2.47"),
    ("D01.Teaching.Krishna.Even", "krishna", "D01.Teaching", "Stand steady, and do the work. Gain and loss alike. That steadiness is the discipline.", P, "BG 2.48"),
    ("D01.Teaching.Arjuna.Why", "arjuna", "D01.Teaching", "If understanding is higher than action, why do you send me into this?", P, "BG 3.1-3.2", {"mode": "full"}),
    ("D01.Teaching.Krishna.Work", "krishna", "D01.Teaching", "No one rests from action even for a moment. Do what is required of you, without clinging. The world is held together by such work.", P, "BG 3.5, 3.8, 3.20", {"mode": "full"}),
    ("D01.Teaching.Krishna.Devotion", "krishna", "D01.Teaching", "And when every teaching has been heard, bring all of it to me. Do not grieve.", P, "BG 18.66", {"mode": "full"}),
    ("D01.Teaching.Arjuna.Stands", "arjuna", "D01.Teaching", "The confusion is gone. I remember myself. I will do as you say.", P, "BG 18.73"),
    ("D01.Vastness.Arjuna.01", "arjuna", "D01.Vastness", "Do not ask me yet what I saw."),
    # --- Battle joined ---------------------------------------------------------
    ("D01.Conches.Krishna.01", "krishna", "D01.Conches", "Rail."),
    ("D01.Conches.Krishna.02", "krishna", "D01.Conches", "He leans before he looses. Watch the shoulder, as Nakula told the boys."),
    # --- The first broken line -------------------------------------------------
    ("D01.BrokenLine.Krishna.01", "krishna", "D01.BrokenLine", "The left has come apart. Listen. You cannot hear their horn."),
    ("D01.BrokenLine.Arjuna.Around", "arjuna", "D01.BrokenLine", "Take us around. Along the low ground."),
    ("D01.BrokenLine.Krishna.Around", "krishna", "D01.BrokenLine", "Around. The wheels will not like it."),
    ("D01.BrokenLine.Arjuna.Tune", "arjuna", "D01.BrokenLine", "Three notes, and the last one falls. That is him. Past the channel."),
    ("D01.BrokenLine.Arjuna.Face", "arjuna", "D01.BrokenLine", "The rein, twice round the left hand. That is him. Past the channel."),
    ("D01.BrokenLine.Dhruva.01", "dhruva", "D01.BrokenLine", "Lord! There is a water-carrier under the cart by the trees. He is alive. I cannot lift it alone."),
    ("D01.BrokenLine.Krishna.Choice", "krishna", "D01.BrokenLine", "The horses cannot cross that channel, and I cannot leave them. You have two feet and one runner. Choose."),
    ("D01.BrokenLine.Arjuna.Entrust", "arjuna", "D01.BrokenLine", "Dhruva. A rider called Vasu, past the channel. Ask him how many bells he tied on his horse. Bring me his answer."),
    ("D01.BrokenLine.Dhruva.Entrust", "dhruva", "D01.BrokenLine", "How many bells. Vasu. I have it."),
    ("D01.BrokenLine.Arjuna.SendDhruva", "arjuna", "D01.BrokenLine", "Dhruva, take two men to the cart. Do not come back without him."),
    ("D01.BrokenLine.Arjuna.Down", "arjuna", "D01.BrokenLine", "Let me down."),
    ("D01.BrokenLine.Krishna.Down", "krishna", "D01.BrokenLine", "Slower. Now."),
    # --- Grove: carrying Mitra -------------------------------------------------
    ("D01.Grove.Mitra.01", "mitra", "D01.Grove", "I can walk."),
    ("D01.Grove.Arjuna.01", "arjuna", "D01.Grove", "You cannot. Put your arm here."),
    ("D01.Grove.Mitra.02", "mitra", "D01.Grove", "The skins burst. All that water, and I'm lying in it thirsty."),
    ("D01.Grove.Mitra.03", "mitra", "D01.Grove", "Who are you with? I didn't see your standard."),
    ("D01.Grove.Arjuna.02", "arjuna", "D01.Grove", "The one with the monkey on it."),
    ("D01.Grove.Mitra.04", "mitra", "D01.Grove", "...Oh."),
    ("D01.Grove.Rival.01", "kalinga_captain", "D01.Grove", "Put him down and I will wait while you do it."),
    ("D01.Grove.Arjuna.03", "arjuna", "D01.Grove", "Then wait."),
    # --- Channel: reaching Vasu -------------------------------------------------
    ("D01.Channel.Vasu.01", "vasu", "D01.Channel", "Whoever you are, keep low. They can see the rim."),
    ("D01.Channel.Rival.01", "kalinga_captain", "D01.Channel", "You are a long way from your chariot."),
    ("D01.Channel.Arjuna.01", "arjuna", "D01.Channel", "Your sister asks how many bells you tied on that horse."),
    ("D01.Channel.Vasu.02", "vasu", "D01.Channel", "Ila sent Arjuna to ask me that."),
    ("D01.Channel.Vasu.03", "vasu", "D01.Channel", "Seven. Tell her seven. She'll count six, and she'll know I kept one."),
    ("D01.Channel.Arjuna.NoPromise", "arjuna", "D01.Channel", "You are Vasu. Your sister was fighting a red thread this morning."),
    ("D01.Channel.Vasu.NoPromise", "vasu", "D01.Channel", "Then she is losing slowly. Tell her I'm still on the left."),
    # --- Reconnect ---------------------------------------------------------------
    ("D01.Reconnect.Arjuna.Call", "arjuna", "D01.Reconnect", "Krishna! Bring me back."),
    ("D01.Reconnect.Krishna.Back", "krishna", "D01.Reconnect", "I see you. Stand where you are."),
    ("D01.Reconnect.Dhruva.Bell", "dhruva", "D01.Reconnect", "I found the horse, lord. Not the rider. They had moved the wounded. I brought this, so she would know I got that far."),
    ("D01.Reconnect.Krishna.Day", "krishna", "D01.Reconnect", "Virata's son Uttara is dead. Shalya struck him down. And Shveta after him, by Bhishma's hand. The Matsyas have lost two sons before dusk.", P, "Bhishma Parva, first day"),
    ("D01.Reconnect.Arjuna.Day", "arjuna", "D01.Reconnect", "Uttara drove for me once. He talked the whole way."),
    # --- The roll ------------------------------------------------------------------
    ("D01.Roll.Ila.01", "ila", "D01.Roll", "Did you see him?"),
    ("D01.Roll.Ila.NoPromise", "ila", "D01.Roll", "You came back by the left. Was anyone still there?"),
    ("D01.Roll.Arjuna.Spoken", "arjuna", "D01.Roll", "Seven. He says you will count six."),
    ("D01.Roll.Ila.Spoken", "ila", "D01.Roll", "He kept one. He always keeps one. ...Wounded where?"),
    ("D01.Roll.Arjuna.Spoken2", "arjuna", "D01.Roll", "The leg. He was giving orders from the ground."),
    ("D01.Roll.Ila.Spoken2", "ila", "D01.Roll", "Then he's well. I'll mark him present. You may tell Krishna I said the thread is done."),
    ("D01.Roll.Arjuna.Unasked", "arjuna", "D01.Roll", "Your brother is alive. Hurt in the leg, past the dry channel. He said to tell you he is still on the left."),
    ("D01.Roll.Ila.Unasked", "ila", "D01.Roll", "You said you couldn't promise. ...I'll mark him present."),
    ("D01.Roll.Arjuna.Delegated", "arjuna", "D01.Roll", "I sent a runner in my place. He found the horse. He brought you this."),
    ("D01.Roll.Ila.Delegated", "ila", "D01.Roll", "That's the low one. It sits nearest the girth. ...So nobody asked him."),
    ("D01.Roll.Arjuna.Delegated2", "arjuna", "D01.Roll", "No. It is still owed."),
    ("D01.Roll.Ila.Delegated2", "ila", "D01.Roll", "I'll leave the line open, then. I don't close a line on a bell."),
    ("D01.Roll.Arjuna.Uncertain", "arjuna", "D01.Roll", "I did not see him. I do not know."),
    ("D01.Roll.Arjuna.WrongTune", "arjuna", "D01.Roll", "I heard a call near the trees. Three notes, rising."),
    ("D01.Roll.Ila.WrongTune", "ila", "D01.Roll", "Rising isn't his. His falls. That was somebody else's brother."),
    ("D01.Roll.Ila.Uncertain", "ila", "D01.Roll", "That's an answer. Most people give me a kinder one, and it's no use to the roll."),
    ("D01.Roll.Ila.Silent", "ila", "D01.Roll", "...No. All right. I'll ask the next one in."),
    ("D01.Roll.Ila.Mitra", "ila", "D01.Roll", "The water-carrier says a man with a monkey on his banner carried him. I wrote it as he said it."),
    ("D01.Roll.Ila.Gap", "ila", "D01.Roll", "That's where the Matsya boys stood this morning. I haven't let anyone put a cart there."),
]

STRINGS = {
    "D01.Title": "Between Two Armies",
    "D01.Knot.Obj": "Follow the bell to Ila",
    "D01.Knot.Fallback": "The attendant with the bell is by the rope line",
    "D01.Yard.Obj": "The practice yard is on the way to the horses",
    "D01.Yard.Fallback": "Watch the shoulder, then brace",
    "D01.Board.Obj": "Find the chariot",
    "D01.Alongside.Obj": "Ask Krishna to come alongside a standard",
    "D01.Alongside.Fallback": "Look toward a standard and call Krishna",
    "D01.Between.Obj": "Find the palm and the altar",
    "D01.Scan.Look": "Rest your gaze",
    "D01.Scan.Cycle": "Change standard",
    "D01.Scan.Enough": "You have seen enough",
    "D01.Scan.List": "List",
    "D01.Scan.Palm": "The white standard with the palm",
    "D01.Scan.Altar": "The gold standard with the altar",
    "D01.Scan.Bull": "The dark red standard with the bull",
    "D01.Scan.Furrow": "The green standard with the furrow",
    "D01.Scan.Read": "Hold your gaze to read the cloth",
    "D01.Scan.Call": "Ask Krishna to come alongside",
    "D01.Between.Fallback": "Rest your view on the white standard with the palm",
    "D01.Memory.Morning": "A morning, years ago",
    "D01.Memory.Show": "Show him",
    "D01.Memory.Skip": "Arjuna remembers a morning from childhood. Bhishma waited for him to finish speaking, rubbing the crease of his glove with his thumb.",
    "D01.Question.Obj": "Speak to Krishna",
    "D01.Teaching.Skip": "Krishna tells Arjuna that his grief is misplaced, that the act belongs to him and its fruit does not, and that he must do what is his to do with a steady mind. Arjuna takes up the bow.",
    "D01.Conches.Obj": "Hold the rail",
    "D01.BrokenLine.Obj": "Find the company on the left",
    "D01.BrokenLine.Fallback": "Ask Krishna to take you around by the low ground",
    "D01.Grove.Obj": "Carry him to the trees",
    "D01.Grove.Fallback": "Keep the tall tree on your right",
    "D01.Channel.Obj": "Follow the dry channel",
    "D01.Channel.Fallback": "Stay below the rim until the bend",
    "D01.Encounter.Skip": "The Kalinga captain presses Arjuna hard and lets him pass.",
    "D01.Reconnect.Obj": "Call Krishna",
    "D01.Roll.Obj": "Return to the rope line",
    "Roll.Mitra.CarriedByArjuna": "Carried from the cart by Arjuna",
    "Roll.Mitra.CarriedByDhruva": "Carried from the cart by Dhruva and two others",
    "Roll.Vasu.SeenByArjuna": "Seen alive past the dry channel, wounded in the leg",
    "Roll.Vasu.BellOnly": "Horse found. Rider not seen. One bell returned",
}

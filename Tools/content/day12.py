"""Day 12 authoring source: The Distant Summons. Run Tools/content/build.py to emit the runtime JSON.

Lines are (key, speaker, beat, text[, kind, source]). The sworn men under Susharma of Trigarta challenging Arjuna to the
south, Arjuna's rule that he does not refuse a challenge, his leaving Satyajit to guard the king, the sworn men coming
back however many fall, Bhagadatta and his elephant breaking the Pandava line meanwhile, Arjuna's return, the weapon
Bhagadatta throws and Krishna taking it on his own chest where it becomes a garland, Arjuna's protest, Krishna's answer,
and the death of the elephant and of Bhagadatta are from the Drona Parva and are only paraphrased. The king's horn as a
thing that thins and stops with distance, the horn-blower Naga, and the choice of whether Arjuna looks back when it
stops are inventions (INV.D12.Horn).
"""
CHAPTER = {
    "id": "D12", "order": 120, "day": 12, "titleKey": "D12.Title", "timeBlock": "morning-to-dusk", "perspective": "arjuna",
    "map": "Kurukshetra_Southern_Ground", "lighting": "D12_Morning_to_Dusk",
    "uniqueRule": "Distance is heard and seen: calls from home thin out and stop.",
    "startBeat": "D12.Open", "next": "D13", "entersWith": ["Fixed.D11.YudhishthiraNotTaken"],
    "sourceLedger": ["DrP.D12.Samsaptakas", "DrP.D12.Bhagadatta", "INV.D12.Horn"],
    "beats": [
 {"id":"D12.Open","objective":"D12.Open.Obj","verbs":["speak","command"],"saveAnchor":"D12.Start","fallback":"D12.Open.Fallback","completions":[
   {"id":"arrived","next":"D12.Turn","writes":{}}]},
 {"id":"D12.Turn","objective":"D12.Turn.Obj","verbs":["shoot","speak"],"saveAnchor":"D12.Turn","fallback":"D12.Turn.Fallback","completions":[
   {"id":"looked_back","next":"D12.Close","writes":{"set":{"D12.Return":"looked_back"}}},
   {"id":"kept_on","next":"D12.Close","writes":{"set":{"D12.Return":"kept_on"}}}]},
 {"id":"D12.Close","objective":"D12.Close.Obj","verbs":["shoot","speak"],"saveAnchor":"D12.End","fallback":"D12.Close.Fallback","fixedFacts":["Fixed.D12.BhagadattaFalls"],"completions":[
   {"id":"ended","next":"@end","writes":{}}]}]
}

LINES = []
def add(beat, rows):
    for r in rows: LINES.append((r[0], r[1], beat) + tuple(r[2:]))
P = ('paraphrase', 'Drona Parva, twelfth day')
add('D12.Open',[
 ('D12.Open.Krishna.01','krishna',"There. From the south. They are calling you by name."),
 ('D12.Open.Yudhishthira.01','yudhishthira',"Susharma and his brothers. They swore at a fire last night, in grass cloth, that they would kill you or not come back.", *P),
 ('D12.Open.Arjuna.01','arjuna',"You know my rule. When I am called out, I go. I have never broken it.", *P),
 ('D12.Open.Yudhishthira.02','yudhishthira',"I know it. So does Drona. That is why they are calling."),
 ('D12.Open.Arjuna.02','arjuna',"Satyajit stands at your wheel today. While he is on his feet you will not be taken.", *P),
 ('D12.Open.Satyajit.01','satyajit',"While I am on my feet. I heard it."),
 ('D12.Open.Yudhishthira.03','yudhishthira',"Naga blows my horn at every quarter of the watch. While you can hear it, I am where you left me."),
 ('D12.Open.Arjuna.03','arjuna',"And if I cannot hear it?"),
 ('D12.Open.Yudhishthira.04','yudhishthira',"Then you are far away. That is all it will mean. Go."),
 ('D12.Open.Krishna.02','krishna',"That is his horn. Count them as we go."),
 ('D12.Open.Arjuna.04','arjuna',"Thinner."),
 ('D12.Open.Krishna.03','krishna',"The ground falls away here, and the wind is from the south. It is not him growing weaker. It is us."),
 ('D12.Open.Arjuna.05','arjuna',"I had to listen for that one."),
 ('D12.Open.Susharma.01','susharma',"Arjuna! You came. They said you would find a reason not to.", *P),
])
add('D12.Turn',[
 ('D12.Turn.Susharma.01','susharma',"We have given away what we own and said the words for our own dead. There is no one here you can frighten.", *P),
 ('D12.Turn.Krishna.01','krishna',"They mean it. Do not look for the one who will break. Shoot."),
 ('D12.Turn.Arjuna.01','arjuna',"They are coming back. The ones who ran have turned round and are coming back.", *P),
 ('D12.Turn.Krishna.02','krishna',"They swore not to leave. Running a little way does not count, to them."),
 ('D12.Turn.Arjuna.02','arjuna',"Was that the horn?"),
 ('D12.Turn.Krishna.03','krishna',"It was the quarter. I did not hear it either."),
 ('D12.Turn.Krishna.04','krishna',"That I heard. That is an elephant, a long way north. An old one."),
 ('D12.Turn.Susharma.02','susharma',"Do not turn your head, Arjuna. We are in front of you."),
 ('D12.Turn.Arjuna.Back','arjuna',"Dust, over the centre. A great deal of it, and no horn."),
 ('D12.Turn.Susharma.Back','susharma',"He is looking over his shoulder! Is that the rule you keep?"),
 ('D12.Turn.Arjuna.Back2','arjuna',"I looked. I have not left. Come on, then."),
 ('D12.Turn.Arjuna.On','arjuna',"I am not looking. If I look I will go, and I gave my word to these men first."),
 ('D12.Turn.Krishna.On','krishna',"Then do not look. I will."),
 ('D12.Turn.Krishna.05','krishna',"Enough of them are down. They cannot follow, and the king's line is broken open. I am turning the car.", *P),
 ('D12.Turn.Arjuna.03','arjuna',"They will say I left."),
 ('D12.Turn.Krishna.06','krishna',"They will say it from here. Hold on."),
])
add('D12.Close',[
 ('D12.Close.Krishna.01','krishna',"Bhagadatta of Pragjyotisha, on Supratika. He was your father's friend. He has been walking through our line since noon.", *P),
 ('D12.Close.Bhagadatta.01','bhagadatta',"Pandu's son. You were a long time coming. I had begun to think they had kept you."),
 ('D12.Close.Arjuna.01','arjuna',"They tried, uncle."),
 ('D12.Close.Bhagadatta.02','bhagadatta',"Then this, before you are ready for it."),
 ('D12.Close.Arjuna.02','arjuna',"You stood up. You took that on yourself. You said you would drive, and not fight.", *P),
 ('D12.Close.Krishna.02','krishna',"That one was mine before it was his. I gave it away long ago and it came down to him. Nothing you have would have stopped it, so I took back what was mine.", *P),
 ('D12.Close.Arjuna.03','arjuna',"It is a garland."),
 ('D12.Close.Krishna.03','krishna',"It is now. He has nothing left like it. Shoot.", *P),
 ('D12.Close.Arjuna.04','arjuna',"He held me on his knee once, in my father's house."),
 ('D12.Close.Krishna.04','krishna',"There. Listen."),
 ('D12.Close.Arjuna.05','arjuna',"The horn. He is where I left him."),
 ('D12.Close.Arjuna.Back','arjuna',"When it stopped I looked, and I stayed, and I knew all the time what I was not seeing."),
 ('D12.Close.Arjuna.On','arjuna',"When it stopped I would not look. You looked for me. I do not know which of us kept my word."),
 ('D12.Close.Krishna.05','krishna',"Today they called you by name, and you could not refuse, and he was not taken. Tomorrow they will do it again, and it is not you they will be waiting for."),
])

STRINGS = {
 'D12.Title': "The Distant Summons", 'D12.Rule': CHAPTER["uniqueRule"],
 'D12.Open.Obj':"Answer the summons",'D12.Open.Fallback':'Tell Krishna to drive south. Listen for the king\'s horn as you go',
 'D12.Open.Prompt':'South',
 'D12.Horn.Near':"The king's horn: clear", 'D12.Horn.Thin':"The king's horn: thin", 'D12.Horn.Faint':"The king's horn: barely there", 'D12.Horn.None':"The king's horn: nothing",
 'D12.Turn.Obj':"Fight the sworn men",'D12.Turn.Fallback':'Loose when they come on. They have sworn not to leave',
 'D12.Turn.Prompt':'Loose',
 'D12.Turn.Choice.Back':'Look back','D12.Turn.Choice.Back.Sub':'North, toward the king',
 'D12.Turn.Choice.On':'Keep on','D12.Turn.Choice.On.Sub':'These men were given your word first',
 'D12.Close.Obj':'Stop Supratika','D12.Close.Fallback':'Bhagadatta is on the elephant. Loose when Krishna brings the car round',
}

LEDGER = [
    ("INV.D12.Horn", "invention", "The king's horn blown at every quarter of the watch, which thins and then cannot be heard as Arjuna is drawn south, the horn-blower Naga, the lines given to Susharma, Satyajit and Bhagadatta, Bhagadatta holding the child Arjuna on his knee, and the choice of whether Arjuna looks back when the horn stops are original to this game. The source gives the oath of the sworn men and their challenge, Arjuna's rule and his leaving Satyajit with the king, the sworn men returning to the fight, Bhagadatta's friendship with Pandu, his elephant breaking the line, Arjuna's return, the thrown weapon that Krishna receives on his chest as a garland, Arjuna's protest and Krishna's answer, and the fall of the elephant and of Bhagadatta.", "Original", True),
]
PEOPLE = []

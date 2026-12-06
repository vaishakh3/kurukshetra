"""Day 11 authoring source: The Man They Must Bring Back. Run Tools/content/build.py to emit the runtime JSON.

Lines are (key, speaker, beat, text[, kind, source]). Drona taking the command, Duryodhana asking for Yudhishthira alive,
Drona agreeing only if Arjuna is drawn away, the report of this reaching Yudhishthira, Arjuna's pledge, Drona breaking
through to the king, the cry that he is taken, Arjuna's arrival and the withdrawal at sunset are from the Drona Parva and
are only paraphrased. The moving ring of guards as a rule of play, the petitioners, Vetra and his case, Drona's offer
spoken across the ring, and the choice of when to judge are inventions (INV.D11.Ring).
"""
CHAPTER = {
    "id": "D11", "order": 110, "day": 11, "titleKey": "D11.Title", "timeBlock": "morning-to-dusk", "perspective": "yudhishthira",
    "closingPerspective": "arjuna",
    "map": "Kurukshetra_Field_Centre", "lighting": "D11_Morning_to_Dusk",
    "uniqueRule": "Being protected is the constraint: movement is weighed against people asking for decisions.",
    "startBeat": "D11.Open", "next": "D12", "entersWith": ["Fixed.D10.BhishmaFalls"],
    "sourceLedger": ["DrP.D11.Command", "INV.D11.Ring"],
    "beats": [
 {"id":"D11.Open","objective":"D11.Open.Obj","verbs":["walk","speak"],"saveAnchor":"D11.Start","fallback":"D11.Open.Fallback","fixedFacts":["Fixed.D11.DronaCommands"],"completions":[
   {"id":"arrived","next":"D11.Turn","writes":{}}]},
 {"id":"D11.Turn","objective":"D11.Turn.Obj","verbs":["speak","command"],"saveAnchor":"D11.Turn","fallback":"D11.Turn.Fallback","completions":[
   {"id":"judged_now","next":"D11.Close","writes":{"set":{"D11.Judgment":"judged_now"}}},
   {"id":"judged_at_night","next":"D11.Close","writes":{"set":{"D11.Judgment":"judged_at_night"}}}]},
 {"id":"D11.Close","objective":"D11.Close.Obj","verbs":["walk","speak"],"saveAnchor":"D11.End","perspective":"arjuna","fixedFacts":["Fixed.D11.YudhishthiraNotTaken"],"completions":[
   {"id":"ended","next":"@end","writes":{}}]}]
}

LINES = []
def add(beat, rows):
    for r in rows: LINES.append((r[0], r[1], beat) + tuple(r[2:]))
P = ('paraphrase', 'Drona Parva, eleventh day')
add('D11.Open',[
 ('D11.Open.Harita.01','harita',"King. Word from across the field, bought last night and heard again this morning. Drona commands them now. Duryodhana asked him for one thing.", *P),
 ('D11.Open.Yudhishthira.01','yudhishthira',"My death."),
 ('D11.Open.Harita.02','harita',"You, alive. Led to him by the hand.", *P),
 ('D11.Open.Arjuna.01','arjuna',"And the teacher agreed to that?"),
 ('D11.Open.Harita.03','harita',"With a condition. Only if Arjuna is drawn away. While Arjuna stands near the king, he said, it cannot be done.", *P),
 ('D11.Open.Arjuna.02','arjuna',"Then here is mine. While I am alive he will not lay a hand on you. The stars will come down first.", *P),
 ('D11.Open.Yudhishthira.02','yudhishthira',"Alive. A dead king ends a war. A living one can be made to sit down at the dice again."),
 ('D11.Open.Krishna.01','krishna',"That is all of it. Go to your car, and go slowly. These men have to go with you."),
 ('D11.Open.Nakula.01','nakula',"Slower, brother. The ring cannot keep up, and a ring with a gap in it is only some men."),
 ('D11.Open.Kuvala.01','kuvala',"King, the water carts. Forty to the centre as yesterday, or do they go left, where Bhima is?"),
 ('D11.Open.Yudhishthira.03','yudhishthira',"Left. Men who are fighting drink more than men who are standing round me."),
 ('D11.Open.Harita.04','harita',"One more, king. This is Vetra, a spearman of the third line. Yesterday in the press he left his place to carry his brother out. The man beside the gap was killed. The line is asking what happens to him."),
 ('D11.Open.Vetra.01','vetra',"I do not deny it. My brother is alive. Dama, who stood on my left, is not."),
 ('D11.Open.Yudhishthira.04','yudhishthira',"Bring him with us. I will hear it at the car."),
 ('D11.Open.Yudhishthira.05','yudhishthira',"Everyone who reaches me wants something decided. Today ten men stand in a ring so that I can go on deciding."),
])
add('D11.Turn',[
 ('D11.Turn.Nakula.01','nakula',"The water-pot standard. He is not going round anyone. He is coming here."),
 ('D11.Turn.Yudhishthira.01','yudhishthira',"He taught me this ring. He knows how many it takes to open it."),
 ('D11.Turn.Nakula.02','nakula',"A man down on the left. Say the word and they close."),
 ('D11.Turn.Vetra.01','vetra',"King! If I am to be punished, say it now. Do not make me stand here with empty hands while they fall."),
 ('D11.Turn.Harita.01','harita',"Not now, fool. Look where he is looking."),
 ('D11.Turn.Yudhishthira.Now','yudhishthira',"You left a gap and a man died in it. There is a gap in front of me. Take up that spear and stand in it. That is the judgment."),
 ('D11.Turn.Vetra.Now','vetra',"Yes, king."),
 ('D11.Turn.Yudhishthira.Night','yudhishthira',"Tonight, Vetra. I will not weigh a man with half my eyes. Get behind the wheel and stay alive until I can."),
 ('D11.Turn.Vetra.Night','vetra',"And if you are not here tonight?"),
 ('D11.Turn.Yudhishthira.Night2','yudhishthira',"Then Drona will have to judge you."),
 ('D11.Turn.Drona.01','drona',"Yudhishthira. Four of yours are down so that you can stand there. Step off the car and walk to me, and it stops."),
 ('D11.Turn.Yudhishthira.02','yudhishthira',"He says it as if it were a kindness. It may be one."),
 ('D11.Turn.Nakula.03','nakula',"They are shouting that you are taken. Their whole line is shouting it.", *P),
 ('D11.Turn.Arjuna.01','arjuna',"Teacher! You said: if Arjuna is drawn away. I am not away."),
 ('D11.Turn.Drona.02','drona',"No. You are not. Then it is not today."),
 ('D11.Turn.Krishna.01','krishna',"The sun is going. He is calling them back.", *P),
])
add('D11.Close',[
 ('D11.Close.Yudhishthira.01','yudhishthira',"Four men, Arjuna. I knew two of their names."),
 ('D11.Close.Arjuna.01','arjuna',"They held."),
 ('D11.Close.Yudhishthira.02','yudhishthira',"They held so that I could be brought home like a pot nobody dropped. I asked Bhishma how to kill him. I have never asked anyone how to be worth this."),
 ('D11.Close.Yudhishthira.Now','yudhishthira',"And I judged a man with my eyes on Drona's standard. He stood where I put him. I do not know that I would have said the same thing in the quiet."),
 ('D11.Close.Vetra.Now','vetra',"It was quick, king, and I knew where to stand. That was enough for today."),
 ('D11.Close.Vetra.Night','vetra',"King. It is night."),
 ('D11.Close.Yudhishthira.Night','yudhishthira',"It is. Sit down, Vetra. Tell me about your brother first, and then about the man on your left."),
 ('D11.Close.Arjuna.02','arjuna',"He will try again tomorrow."),
 ('D11.Close.Krishna.01','krishna',"He will not try while you are near. So tomorrow somebody will call you far away, by name, and you will not be able to refuse."),
 ('D11.Close.Arjuna.03','arjuna',"Then who stands here?"),
 ('D11.Close.Yudhishthira.03','yudhishthira',"The same ring. Fewer."),
])

STRINGS = {
 'D11.Title': "The Man They Must Bring Back", 'D11.Rule': CHAPTER["uniqueRule"],
 'D11.Open.Obj':"Walk to your car inside the ring",'D11.Open.Fallback':'You are Yudhishthira. The guards move with you; if you outpace them you must wait',
 'D11.Open.Obj.Wait':'Wait for the ring',
 'D11.Turn.Obj':"Hold the ring",'D11.Turn.Fallback':'When a man falls, give the word and the ring closes',
 'D11.Turn.Prompt':'Close the ring',
 'D11.Turn.Choice.Now':'Judge him now','D11.Turn.Choice.Now.Sub':'While the ring is breaking',
 'D11.Turn.Choice.Night':'Tell him: tonight','D11.Turn.Choice.Night.Sub':'When you can look at him',
 'D11.Close.Obj':'Go to your brother','D11.Close.Fallback':'You are Arjuna. Yudhishthira is standing by his car',
}

LEDGER = [
    ("INV.D11.Ring", "invention", "The ring of guards that moves with the king as a rule of play, the water-master Kuvala, the scout Harita, the spearman Vetra and his case, Drona's offer spoken across the ring, and the choice of whether Yudhishthira judges Vetra during the attack or at night are original to this game. The source gives Drona's undertaking and its condition, the report reaching Yudhishthira, Arjuna's pledge, the cry that the king is taken, Arjuna's arrival and the withdrawal at sunset.", "Original", True),
]
PEOPLE = []

"""Day 9 authoring source: The Vow Strains. Run Tools/content/build.py to emit the runtime JSON.

Lines are (key, speaker, beat, text[, kind, source]). Krishna leaving the car a second time and going at Bhishma on foot with
the whip in his hand, Arjuna running after him, seizing him and stopping him at the tenth step, Bhishma's welcome, and the
Pandavas going unarmed to Bhishma that night to ask how he may be brought down, with his answer that he will not fight one
who was born a woman, are from the Bhishma Parva and are only paraphrased. The counted steps as play, the unlit walk in which
the brothers keep abreast, and the question of who speaks first are inventions (INV.D09.Abreast).
"""
CHAPTER = {
    "id": "D09", "order": 90, "day": 9, "titleKey": "D09.Title", "timeBlock": "afternoon-to-night", "perspective": "arjuna",
    "map": "Kurukshetra_Field_Centre+Kaurava_Camp_Night", "lighting": "D09_Afternoon_to_Night",
    "uniqueRule": "One continuous moving event; afterwards a walk in which nobody leads.",
    "startBeat": "D09.Open", "next": "D10", "entersWith": ["Fixed.D03.KrishnaAdvancesOnBhishma"],
    "sourceLedger": ["BhP.D09.Whip", "BhP.D09.NightVisit", "INV.D09.Abreast"],
    "beats": [
 {"id":"D09.Open","objective":"D09.Open.Obj","verbs":["ride","run","hold","speak"],"saveAnchor":"D09.Start","fallback":"D09.Open.Fallback","completions":[
   {"id":"arrived","next":"D09.Turn","writes":{}}]},
 {"id":"D09.Turn","objective":"D09.Turn.Obj","verbs":["walk","speak"],"saveAnchor":"D09.Turn","fallback":"D09.Turn.Fallback","completions":[
   {"id":"asked_himself","next":"D09.Close","writes":{"set":{"D09.Asked":"asked_himself"}}},
   {"id":"let_yudhishthira_ask","next":"D09.Close","writes":{"set":{"D09.Asked":"let_yudhishthira_ask"}}}]},
 {"id":"D09.Close","objective":"D09.Close.Obj","verbs":["walk","speak"],"saveAnchor":"D09.End","fixedFacts":["Fixed.D09.KrishnaAdvancesAgain","Fixed.D09.BhishmaTellsTheWay"],"completions":[
   {"id":"ended","next":"@end","writes":{}}]}]
}

LINES = []
def add(beat, rows):
    for r in rows: LINES.append((r[0], r[1], beat) + tuple(r[2:]))
add('D09.Open',[
 ('D09.Open.Krishna.01','krishna',"Nine days. Look at your line. He is burning it like dry grass, and you are shooting at his banner pole.", 'paraphrase', 'Bhishma Parva, ninth day'),
 ('D09.Open.Arjuna.01','arjuna',"He carried me on his knee. I called him father once, and he said: I am your father's father, child."),
 ('D09.Open.Krishna.02','krishna',"I know what he is to you. I have driven you past him for nine days, knowing it."),
 ('D09.Open.Arjuna.02','arjuna',"Take us in closer. I will do better."),
 ('D09.Open.Krishna.03','krishna',"You said that on the third day."),
 ('D09.Open.Arjuna.03','arjuna',"Krishna? The reins. Krishna, you have left the reins."),
 ('D09.Open.Arjuna.04','arjuna',"He has only the whip. He swore to carry no weapon, and he is walking at Bhishma with a horse-whip.", 'paraphrase', 'Bhishma Parva, ninth day'),
 ('D09.Open.Bhishma.01','bhishma',"Come, lotus-eyed. Come on. Strike me down off this car and I am honoured in three worlds.", 'paraphrase', 'Bhishma Parva, ninth day'),
 ('D09.Open.Arjuna.Hold','arjuna',"Stop. Stop! It is my vow you are breaking for me, not only yours."),
 ('D09.Open.Arjuna.05','arjuna',"Ten steps. You dragged me ten steps.", 'paraphrase', 'Bhishma Parva, ninth day'),
 ('D09.Open.Krishna.04','krishna',"And on the eleventh?"),
 ('D09.Open.Arjuna.06','arjuna',"There is no eleventh. Go back to the car. I swear it by my sons and my brothers: I will bring him down."),
 ('D09.Open.Krishna.05','krishna',"You swore that on the third day too. I am going back because you held on, not because you swore."),
 ('D09.Open.Bhishma.02','bhishma',"Twice now he has come for me on foot, and twice you have taken him from me, Arjuna. An old man could hold that against you."),
])
add('D09.Turn',[
 ('D09.Turn.Yudhishthira.01','yudhishthira',"No armour. No bows. We go as his grandsons or we do not go.", 'paraphrase', 'Bhishma Parva, ninth night'),
 ('D09.Turn.Bhima.01','bhima',"Five men walking into his camp at night with empty hands. If this were anyone else's plan I would call it a trap for fools."),
 ('D09.Turn.Krishna.01','krishna',"It is not a plan. It is a question. He has been waiting nine days for someone to ask it."),
 ('D09.Turn.Bhima.02','bhima',"Then who walks in front?"),
 ('D09.Turn.Yudhishthira.02','yudhishthira',"Nobody. Whoever walks in front has decided what we came for."),
 ('D09.Turn.Arjuna.01','arjuna',"There is no lamp on this path."),
 ('D09.Turn.Krishna.02','krishna',"There is one at the end of it. Keep abreast and you will not need another."),
 ('D09.Turn.Bhima.03','bhima',"You stopped. Why have we all stopped?"),
 ('D09.Turn.Bhishma.01','bhishma',"I know those feet. Five, and one who walks as if the ground had asked him to. Come into the light, children."),
 ('D09.Turn.Bhishma.02','bhishma',"You have not come to ask after my health."),
 ('D09.Turn.Arjuna.Ask','arjuna',"Grandfather. While you stand, we cannot win, and I cannot make my hand finish what it begins against you. Tell me how you are to be brought down."),
 ('D09.Turn.Bhishma.Arjuna','bhishma',"So it is you who asks. Good. The one who must do it should be the one who hears it."),
 ('D09.Turn.Yudhishthira.Ask','yudhishthira',"Grandfather. You promised me counsel though you fight for him. While you stand we cannot win. Tell us how you are to be brought down.", 'paraphrase', 'Bhishma Parva, ninth night'),
 ('D09.Turn.Bhishma.Yudhi','bhishma',"The king asks, as a king should. And the one who must do it stands behind him and looks at the lamp."),
])
add('D09.Close',[
 ('D09.Close.Bhishma.01','bhishma',"Hear it, then. I do not fight a man who has thrown down his weapon, or one who has fallen, or one who was born a woman.", 'paraphrase', 'Bhishma Parva, ninth night'),
 ('D09.Close.Bhishma.02','bhishma',"There is one in your army, Drupada's child Shikhandi, who was born a woman. Put Shikhandi before you, Arjuna. I will not raise my bow. Then shoot.", 'paraphrase', 'Bhishma Parva, ninth night'),
 ('D09.Close.Arjuna.01','arjuna',"From behind another's back."),
 ('D09.Close.Bhishma.03','bhishma',"From wherever you can stand. I am tired, child. I have been tired since before you were born, and nobody has asked."),
 ('D09.Close.Arjuna.Asked','arjuna',"I asked."),
 ('D09.Close.Bhishma.Asked','bhishma',"You did. Remember tomorrow that you asked, and that I answered gladly."),
 ('D09.Close.Arjuna.Silent','arjuna',"I let my brother ask."),
 ('D09.Close.Bhishma.Silent','bhishma',"I saw. Tomorrow nobody can do the other part for you."),
 ('D09.Close.Yudhishthira.01','yudhishthira',"We have what we came for."),
 ('D09.Close.Bhima.01','bhima',"Then why does nobody want to be the first to turn round?"),
 ('D09.Close.Krishna.01','krishna',"Abreast, as you came. It is the last night you can walk away from him."),
])

STRINGS = {
 'D09.Title': "The Vow Strains", 'D09.Rule': CHAPTER["uniqueRule"],
 'D09.Open.Obj':"Bhishma's front, the ninth afternoon",'D09.Open.Fallback':'Krishna drives. Watch the palm standard',
 'D09.Open.Obj.Run':'Stop him','D09.Open.Fallback.Run':'Krishna is on foot, walking at Bhishma. Run to him and take hold',
 'D09.Open.Obj.Hold':'Hold on','D09.Open.Step':'step',
 'D09.Turn.Obj':"Walk to Bhishma's lamp. Nobody leads",'D09.Turn.Fallback':'The others move only as you do, and keep abreast. The lamp is ahead',
 'D09.Turn.Obj.Ask':'Someone has to ask',
 'D09.Turn.Choice.Self':'Ask him yourself','D09.Turn.Choice.Self.Sub':'The one who must do it says it aloud',
 'D09.Turn.Choice.Yudhi':'Let Yudhishthira ask','D09.Turn.Choice.Yudhi.Sub':'The king asks. You stand behind him',
 'D09.Close.Obj':'Walk back. Nobody leads','D09.Close.Fallback':'Turn from the lamp and walk; the others will keep abreast',
}

LEDGER = [
    ("INV.D09.Abreast", "invention", "The counted steps as play, the unlit walk in which the brothers keep abreast and nobody leads, and the question of whether Arjuna or Yudhishthira speaks first are original to this game. In the source Yudhishthira speaks for the brothers.", "Original", True),
]
PEOPLE = []

"""Day 17 authoring source: The Wheel in the Earth. Run Tools/content/build.py to emit the runtime JSON.

Lines are (key, speaker, beat, text[, kind, source]). Shalya driving Karna, Bhima killing Duhshasana in fulfilment of the
vow made at the dice hall, the serpent arrow that Krishna answers by pressing the car down so that it takes only Arjuna's
diadem, Karna's wheel sinking, Karna asking for time in the name of the rule, Krishna's answer naming the hall and
Abhimanyu, and Arjuna's last arrow are from the Karna Parva and are only paraphrased. What Bhima does to Duhshasana's body
is in the source and is not shown or described here. The three raised hands (Bhima's, Karna's, Arjuna's), Arjuna's lines
before and after, the ride back between the two armies and its choice, and everything said at dusk are inventions
(INV.D17.Hands). Nobody on the Pandava side yet knows whose son Karna is.
"""
CHAPTER = {
    "id": "D17", "order": 170, "day": 17, "titleKey": "D17.Title", "timeBlock": "morning-to-dusk", "perspective": "arjuna",
    "map": "Soft_Ground_West_of_the_Channel", "lighting": "D17_Morning_to_Dusk",
    "uniqueRule": "Three movements built on mirrored gestures, with breath between them.",
    "startBeat": "D17.Open", "next": "D18", "entersWith": ["Fixed.D16.NakulaSpared"],
    "sourceLedger": ["KaP.D17.Karna", "INV.D17.Hands"],
    "beats": [
 {"id":"D17.Open","objective":"D17.Open.Obj","verbs":["ride","watch","speak"],"saveAnchor":"D17.Start","fallback":"D17.Open.Fallback","fixedFacts":["Fixed.D17.DuhshasanaFalls"],"completions":[
   {"id":"arrived","next":"D17.Turn","writes":{}}]},
 {"id":"D17.Turn","objective":"D17.Turn.Obj","verbs":["shoot","brace","choose"],"saveAnchor":"D17.Turn","fallback":"D17.Turn.Fallback","fixedFacts":["Fixed.D17.KarnaFalls"],"completions":[
   {"id":"met_their_eyes","next":"D17.Close","writes":{"set":{"D17.RideBack":"met_their_eyes"}}},
   {"id":"looked_ahead","next":"D17.Close","writes":{"set":{"D17.RideBack":"looked_ahead"}}}]},
 {"id":"D17.Close","objective":"D17.Close.Obj","verbs":["walk","speak"],"saveAnchor":"D17.End","fallback":"D17.Close.Fallback","completions":[
   {"id":"ended","next":"@end","writes":{}}]}]
}

LINES = []
def add(beat, rows):
    for r in rows: LINES.append((r[0], r[1], beat) + tuple(r[2:]))
P = ('paraphrase', 'Karna Parva, seventeenth day')
add('D17.Open',[
 ('D17.Open.Krishna.01','krishna',"Look at his car. Shalya has the reins today. Karna asked for a king to drive him, so that he would have what you have.", *P),
 ('D17.Open.Arjuna.01','arjuna',"He does not have what I have. Shalya has been telling him since dawn that he will lose."),
 ('D17.Open.Krishna.02','krishna',"Yes. Remember that when you count the things that were fair today."),
 ('D17.Open.Krishna.03','krishna',"Hold the car here. Something is being finished on the left that is older than this war.", *P),
 ('D17.Open.Bhima.01','bhima',"Duhshasana! Thirteen years ago, in a hall, I raised this hand and said what I would do to you. Every man here who was in that hall, look at the hand.", *P),
 ('D17.Open.Duh.01','duhshasana',"I remember the hall. I remember whose hair was in my fist. Come and collect, cook.", *P),
 ('D17.Open.Arjuna.02','arjuna',"I should go to him."),
 ('D17.Open.Krishna.04','krishna',"No. He did not ask anyone to be beside him when he swore it. Do not look away either."),
 ('D17.Open.Bhima.02','bhima',"It is kept. All of it. Tell her it is kept.", *P),
 ('D17.Open.Arjuna.03','arjuna',"Nobody on either side is moving."),
 ('D17.Open.Krishna.05','krishna',"They have seen a vow kept to the letter. Most men never see one. Give them a breath. Then drive: Karna is coming for you now, and he has seen it too."),
])
add('D17.Turn',[
 ('D17.Turn.Karna.01','karna',"Arjuna. I have waited for this since a tournament where they would not let me string my bow against you. Nobody is going to ask my father's name today.", *P),
 ('D17.Turn.Arjuna.01','arjuna',"Nobody is. Shoot."),
 ('D17.Turn.Krishna.01','krishna',"That one is not an arrow. Down. Hold the rail.", *P),
 ('D17.Turn.Arjuna.02','arjuna',"My diadem."),
 ('D17.Turn.Krishna.02','krishna',"It was aimed at what was under it. Tie your hair back with the cloth and stand up.", *P),
 ('D17.Turn.Shalya.01','shalya',"The left wheel. Karna, the ground has it to the hub. I cannot pull it out with horses.", *P),
 ('D17.Turn.Karna.02','karna',"Wait. Arjuna, wait. My wheel is in the earth. You know the rule: a man on a car does not shoot a man on the ground. Give me the time it takes to lift it.", *P),
 ('D17.Turn.Krishna.03','krishna',"Now he remembers the rule. Karna, where was the rule when Draupadi was dragged into the hall and you laughed? Where was it when six of you stood round a boy with no bow?", *P),
 ('D17.Turn.Karna.03','karna',"..."),
 ('D17.Turn.Krishna.04','krishna',"He has no answer. Yesterday he held his arm for a reason he did not tell anyone. You have no such reason. Arjuna."),
 ('D17.Turn.Arjuna.03','arjuna',"He is on his knees with his hand up."),
 ('D17.Turn.Krishna.05','krishna',"So was Bhima's, this morning. A raised hand means what the man raising it has done. Loose.", *P),
 ('D17.Turn.Arjuna.Wait','arjuna',"I am not holding because he asked. I am holding because my hand has not done it yet."),
 ('D17.Turn.Krishna.06','krishna',"It is done. Put the bow down for a moment. You are allowed that."),
 ('D17.Turn.Arjuna.04','arjuna',"He looked at me as though he knew me. Not as an enemy. As though he knew me."),
 ('D17.Turn.Krishna.07','krishna',"We go back between the two armies. Both of them will be looking at you."),
 ('D17.Turn.Arjuna.Eyes','arjuna',"Their men are not angry. They look the way ours looked the night the boy did not come back. I did not expect them to have the same face."),
 ('D17.Turn.Arjuna.Ahead','arjuna',"I kept my eyes on the horses' ears. I know what is on each side of me. I can hear that nobody is cheering."),
])
add('D17.Close',[
 ('D17.Close.Yudh.01','yudhishthira',"Is it true? I will not believe a runner. Karna?", *P),
 ('D17.Close.Arjuna.01','arjuna',"With his wheel in the ground and his hand up. Put that on the roll as well."),
 ('D17.Close.Nakula.01','nakula',"Yesterday he had his bow round my neck and told me to ask our mother how many sons she has. I have not asked her. I do not think I want to tonight."),
 ('D17.Close.Bhima.01','bhima',"My hand is clean. I washed it. It does not feel the way I thought it would for thirteen years."),
 ('D17.Close.Arjuna.Eyes','arjuna',"I looked at their men on the way back. They had a commander for two days and they loved him. Somebody over there is writing his name on a roll like ours."),
 ('D17.Close.Arjuna.Ahead','arjuna',"I did not look at their men on the way back. I am telling you so that nobody says I rode back proud. I rode back not looking."),
 ('D17.Close.Krishna.01','krishna',"Three hands were raised today. Bhima's, to keep a promise. Karna's, to ask for time. Yours, to end it. Do not let anyone tell you tomorrow that they were the same gesture, or that they were different."),
 ('D17.Close.Yudh.02','yudhishthira',"One day more. Then there is nobody left over there to lead them."),
])

STRINGS = {
 'D17.Title': 'The Wheel in the Earth', 'D17.Rule': CHAPTER["uniqueRule"],
 'D17.Open.Obj':'Hold the car and watch the left','D17.Open.Fallback':'Stay where Krishna has stopped the car',
 'D17.Open.Raise':'Raise your hand to him','D17.Open.Breath':'Breathe',
 'D17.Turn.Obj':'Karna','D17.Turn.Fallback':'Answer each of his arrows with one of yours',
 'D17.Turn.Loose':'Loose','D17.Turn.Brace':'Hold the rail',
 'D17.Turn.Last.Obj':'His wheel is in the earth','D17.Turn.Last.Sub':'Loose when your hand is ready',
 'D17.Turn.Choice':'The ride back between the armies',
 'D17.Turn.Choice.Eyes':'Look at the men on both sides','D17.Turn.Choice.Eyes.Sub':'Meet their eyes as you pass',
 'D17.Turn.Choice.Ahead':'Look ahead, over the horses','D17.Turn.Choice.Ahead.Sub':'Let them look at you',
 'D17.Close.Obj':'Walk in to your brothers','D17.Close.Fallback':'Walk to the fire',
 'Speaker.duhshasana':'Duhshasana','Speaker.shalya':'Shalya',
}

LEDGER = [
    ("INV.D17.Hands", "invention", "The three raised hands as a linking device, Arjuna raising his own hand toward Bhima, the pause in which the player may wait before the last arrow, Arjuna's and Krishna's lines before and after Karna's fall, the ride back between the two armies and the choice of where to look, and the conversation at dusk are original to this game. What Bhima does after Duhshasana falls is in the Karna Parva and is deliberately neither shown nor described.", "Original", True),
]
PEOPLE = []

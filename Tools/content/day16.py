"""Day 16 authoring source: The Other Side of the Sun. Run Tools/content/build.py to emit the runtime JSON.

Lines are (key, speaker, beat, text[, kind, source]). Karna's installation as commander on the sixteenth morning, his
defeat of Nakula (bow cut, car broken, Nakula on foot), Karna hooking his bow about Nakula's neck, telling him to go back
to where Krishna and Arjuna are, and letting him live because of what he had promised Kunti are from the Karna Parva and
are only paraphrased; the promise itself (that he would kill none of her sons but Arjuna) is from the Udyoga Parva.
Karna's habit of refusing nothing asked of him at his morning worship is from the source. Dhruva the spearman and what he
asks for, the two men at the fire, the driver's lines, the hold in which the player must not loose, and everything said
in the Pandava camp at dusk are inventions (INV.D16.Restraint). Nobody on the Pandava side knows whose son Karna is.
"""
CHAPTER = {
    "id": "D16", "order": 160, "day": 16, "titleKey": "D16.Title", "timeBlock": "dawn-to-dusk", "perspective": "karna", "closingPerspective": "nakula",
    "map": "Kaurava_Camp_and_Field", "lighting": "D16_Dawn_to_Dusk",
    "uniqueRule": "Restraint is the difficult ending of the encounter.",
    "startBeat": "D16.Open", "next": "D17", "entersWith": ["Fixed.D15.DronaFalls"],
    "sourceLedger": ["KaP.D16.Nakula", "INV.D16.Restraint"],
    "beats": [
 {"id":"D16.Open","objective":"D16.Open.Obj","verbs":["walk","speak","choose"],"saveAnchor":"D16.Start","fallback":"D16.Open.Fallback","fixedFacts":["Fixed.D16.KarnaCommands"],"completions":[
   {"id":"gave_it_openly","next":"D16.Turn","writes":{"set":{"D16.Gift":"gave_it_openly"}}},
   {"id":"gave_it_unseen","next":"D16.Turn","writes":{"set":{"D16.Gift":"gave_it_unseen"}}}]},
 {"id":"D16.Turn","objective":"D16.Turn.Obj","verbs":["shoot","withhold"],"saveAnchor":"D16.Turn","fallback":"D16.Turn.Fallback","fixedFacts":["Fixed.D16.NakulaSpared"],"completions":[
   {"id":"let_go","next":"D16.Close","writes":{}}]},
 {"id":"D16.Close","objective":"D16.Close.Obj","verbs":["walk","speak"],"saveAnchor":"D16.End","fallback":"D16.Close.Fallback","completions":[
   {"id":"returned","next":"@end","writes":{}}]}]
}

LINES = []
def add(beat, rows):
    for r in rows: LINES.append((r[0], r[1], beat) + tuple(r[2:]))
P = ('paraphrase', 'Karna Parva, sixteenth day')
add('D16.Open',[
 ('D16.Open.Dur.01','duryodhana',"Bhishma is on his arrows. Drona is ash. I am not going to ask a third old man to love the other side while he fights for mine. Karna. Take the army.", *P),
 ('D16.Open.Karna.01','karna',"For ten days I sat in my tent because Bhishma would not have me on his field. I have been ready since before you asked.", *P),
 ('D16.Open.Dur.02','duryodhana',"Then give me Arjuna."),
 ('D16.Open.Karna.02','karna',"Arjuna, yes. I have never promised you anything else, and I am not going to start promising this morning."),
 ('D16.Open.Fire.01','ksoldier',"They killed him sitting down. A teacher, with his bow on the floor of the car. That is who is over there."),
 ('D16.Open.Fire.02','ksoldier2',"My brother is over there. He carries water for the Matsyas. He says the same of us, about the boy in the wheel."),
 ('D16.Open.Fire.03','ksoldier',"The commander."),
 ('D16.Open.Karna.03','karna',"Sit. Eat while it is hot. You are both right, and it will not help either of you by noon."),
 ('D16.Open.Dhruva.01','dhruva',"Lord. They say that at this hour you refuse nothing. I am Dhruva, of the fourth line of spears. I have nothing to send my mother if I am not on tomorrow's roll. I am asking for something of yours she could sell.", *P),
 ('D16.Open.Karna.04','karna',"They say it because it is true. Hold out your hand."),
 ('D16.Open.Karna.Open','karna',"Here, where your line can see. It is gold; she is to sell it and not keep it for my name. Now every man in the fourth has seen what asking costs: nothing."),
 ('D16.Open.Dhruva.Open','dhruva',"They will all come, lord."),
 ('D16.Open.Karna.Open.02','karna',"Let them. I have another arm."),
 ('D16.Open.Karna.Unseen','karna',"Go to your place, Dhruva. Look in the binding of your spear when the horns go."),
 ('D16.Open.Dhruva.Unseen','dhruva',"Lord, I do not understand."),
 ('D16.Open.Karna.Unseen.02','karna',"You do not have to. A thing given in front of a hundred men is half given to the hundred."),
 ('D16.Open.Driver.01','kdriver',"Your left arm is bare, lord. On your first morning."),
 ('D16.Open.Karna.05','karna',"Then they will know which side to aim at. Drive."),
])
add('D16.Turn',[
 ('D16.Turn.Nakula.01','nakula',"Karna! You are the root of all of it. Every insult in that hall had your voice in it. Today I pull the root.", *P),
 ('D16.Turn.Karna.01','karna',"Strike, then. Let me see what Madri's son has learned. Afterward we will talk about roots.", *P),
 ('D16.Turn.Driver.01','kdriver',"His bow is gone."),
 ('D16.Turn.Driver.02','kdriver',"His driver is down. The car is finished."),
 ('D16.Turn.Driver.03','kdriver',"He is on foot, lord, with a sword. He is running. There is nothing between you and him."),
 ('D16.Turn.Karna.Hold','karna',"No."),
 ('D16.Turn.Karna.Hold.02','karna',"I said no. It is my own arm I am speaking to."),
 ('D16.Turn.Karna.02','karna',"Stand still. This is my bow. Feel the weight of it on your neck; that is as near as it comes to you.", *P),
 ('D16.Turn.Karna.03','karna',"You said a great deal this morning. Do not fight those who are more than you are. Go back to where Krishna and Arjuna are standing, or go home, son of Madri.", *P),
 ('D16.Turn.Nakula.02','nakula',"Why?"),
 ('D16.Turn.Karna.04','karna',"Ask your mother how many sons she has. Go."),
 ('D16.Turn.Driver.04','kdriver',"You had him, lord. The king will hear that you had him."),
 ('D16.Turn.Karna.05','karna',"I gave that one away before the war began, to someone who asked me at the right hour. I kept Arjuna. Drive.", 'paraphrase', 'Udyoga Parva; Karna Parva, sixteenth day'),
])
add('D16.Close',[
 ('D16.Close.Sahadeva.01','sahadeva',"There is a line round your neck."),
 ('D16.Close.Nakula.01','nakula',"A bowstring. His. He hung the bow on me like a yoke on an ox and told me to go home.", *P),
 ('D16.Close.Yudh.01','yudhishthira',"He has killed better-armed men than you this week without stopping to speak to them. Why are you alive?"),
 ('D16.Close.Nakula.02','nakula',"I asked him. He told me to ask our mother how many sons she has."),
 ('D16.Close.Sahadeva.02','sahadeva',"Five. Everyone knows it is five."),
 ('D16.Close.Nakula.Open','nakula',"His left arm was bare. Their spearmen were shouting it down the line: the commander gave his ring to a foot soldier before the sun was up. They were proud of him. I had not thought of them as having anyone to be proud of."),
 ('D16.Close.Nakula.Unseen','nakula',"His left arm was bare. A commander on his first morning with a ring missing, and nobody on that side seemed to know why. He did not look like a man who loses things."),
 ('D16.Close.Yudh.02','yudhishthira',"Put it on the roll as it happened. Nakula, taken and let go. I do not know what to call it and I will not have Ila guess."),
 ('D16.Close.Nakula.03','nakula',"He looked at me the way you look at something you have already promised to somebody else."),
])

STRINGS = {
 'D16.Title': 'The Other Side of the Sun', 'D16.Rule': CHAPTER["uniqueRule"],
 'D16.Open.Obj':'Walk down through the camp to your car','D16.Open.Fallback':'Follow the lane to the marker. Stop where men speak to you',
 'D16.Open.Choice':'The ring from your left arm',
 'D16.Open.Choice.Open':'Give it here, in front of his line','D16.Open.Choice.Open.Sub':'So they see that asking costs nothing',
 'D16.Open.Choice.Unseen':'Send him to his place and leave it in his spear','D16.Open.Choice.Unseen.Sub':'So that it is given to him alone',
 'D16.Turn.Obj':'Nakula','D16.Turn.Fallback':'Loose when you are asked to',
 'D16.Turn.Loose':'Loose',
 'D16.Turn.Hold.Obj':'He is one of Kunti\'s sons','D16.Turn.Hold.Sub':'Do nothing',
 'D16.Turn.Hold.Fallback':'Keep your hand off the string until the count runs out',
 'D16.Close.Obj':'Walk back to your brothers','D16.Close.Fallback':'Walk to the fire',
}

LEDGER = [
    ("INV.D16.Restraint", "invention", "Dhruva the spearman and his request, the two Kaurava soldiers at the fire, Karna's driver and his lines, the choice of giving the arm-ring openly or unseen, the hold in which the player is offered the shot at Nakula and must not take it, Karna's 'ask your mother how many sons she has', and the conversation among Nakula, Sahadeva and Yudhishthira at dusk are original to this game. The source gives Karna's installation, his defeat of Nakula, the bow hung about Nakula's neck, the taunt, the release in memory of his word to Kunti, and his practice of refusing no request made at his worship.", "Original", True),
]
PEOPLE = []

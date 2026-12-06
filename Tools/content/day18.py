"""Day 18 authoring source: Water Without Wind. Run Tools/content/build.py to emit the runtime JSON.

Lines are (key, speaker, beat, text[, kind, source]). Shalya commanding on the last day and falling to Yudhishthira's dart,
Sahadeva killing Shakuni as he swore in the dice hall, Duryodhana walking alone to the lake and holding its water still
over himself, the hunters who carried meat to Bhima reporting where he went, Yudhishthira calling him out and offering
him single combat with any one brother for the whole kingdom, Krishna's rebuke of that offer, the mace duel, Arjuna's
signal on his own thigh, the blow below the navel, Yudhishthira stopping Bhima's foot, Balarama's anger, Duryodhana's
answer that he has ruled and that the victors inherit an empty earth, Krishna making Arjuna step down first and the car
burning once Krishna leaves it, and Krishna's advice to spend the night outside the camp are from the Shalya Parva and are
only paraphrased. The wounded spearman, the walk through the emptied field, Yudhishthira's reflection in the water, the
choice of whether Bhima stays by the fallen man, and what is said in either case are inventions (INV.D18.Water).
"""
CHAPTER = {
    "id": "D18", "order": 180, "day": 18, "titleKey": "D18.Title", "timeBlock": "morning-to-dusk", "perspective": "yudhishthira",
    "map": "The_Lake", "lighting": "D18_Morning_to_Dusk",
    "uniqueRule": "A great army reduced to a handful of voices; search by reflection, testimony and silence.",
    "startBeat": "D18.Open", "next": "A01", "entersWith": ["Fixed.D17.KarnaFalls"],
    "sourceLedger": ["ShP.D18.Shalya", "ShP.D18.Lake", "ShP.D18.Chariot", "INV.D18.Water"],
    "beats": [
 {"id":"D18.Open","objective":"D18.Open.Obj","verbs":["walk","throw","ask","listen"],"saveAnchor":"D18.Start","fallback":"D18.Open.Fallback","fixedFacts":["Fixed.D18.ShalyaFalls","Fixed.D18.ShakuniFalls"],"completions":[
   {"id":"arrived","next":"D18.Turn","writes":{}}]},
 {"id":"D18.Turn","objective":"D18.Turn.Obj","verbs":["strike","brace","choose"],"saveAnchor":"D18.Turn","fallback":"D18.Turn.Fallback","perspective":"bhima","fixedFacts":["Fixed.D18.DuryodhanaStruckDown"],"completions":[
   {"id":"stayed","next":"D18.Close","writes":{"set":{"D18.ByTheWater":"stayed"}}},
   {"id":"walked_away","next":"D18.Close","writes":{"set":{"D18.ByTheWater":"walked_away"}}}]},
 {"id":"D18.Close","objective":"D18.Close.Obj","verbs":["step down","watch","speak"],"saveAnchor":"D18.End","fallback":"D18.Close.Fallback","perspective":"arjuna","fixedFacts":["Fixed.D18.ChariotBurns"],"completions":[
   {"id":"ended","next":"@end","writes":{}}]}]
}

LINES = []
def add(beat, rows):
    for r in rows: LINES.append((r[0], r[1], beat) + tuple(r[2:]))
P = ('paraphrase', 'Shalya Parva, eighteenth day')
add('D18.Open',[
 ('D18.Open.Krishna.01','krishna',"Shalya commands what is left of them. He is your mother's brother, and he is the best of them still standing. It has to be you.", *P),
 ('D18.Open.Yudh.01','yudhishthira',"Me. Of the five of us, you choose the one who has killed nobody of his own blood."),
 ('D18.Open.Krishna.02','krishna',"That is why. He will not expect it to be hard from you. Take the dart from Sahadeva.", *P),
 ('D18.Open.Shalya.01','shalya',"Nephew. They sent the gentle one. Good. I drove Karna to his death yesterday telling him the truth the whole way. Do not be gentle with me.", *P),
 ('D18.Open.Yudh.02','yudhishthira',"Uncle. You gave me your blessing before the first day. I am using it."),
 ('D18.Open.Yudh.03','yudhishthira',"He fell with his arms open, the way a man lies down on ground he owns.", *P),
 ('D18.Open.Sahadeva.01','sahadeva',"Shakuni is dead. I said in the hall that I would do it, and nobody heard me because Bhima was shouting. I heard me.", *P),
 ('D18.Open.Yudh.04','yudhishthira',"Listen. Yesterday you could not hear a man beside you on this field."),
 ('D18.Open.Krishna.03','krishna',"Eleven armies came here on their side. Count the voices you can hear now. Duryodhana is not among the dead. Find who saw him.", *P),
 ('D18.Open.Spear.01','spearman',"The king? He got down from a dead horse and walked. East. He had his mace on his shoulder and he did not look at any of us."),
 ('D18.Open.Spear.02','spearman',"I held a spear for him for eighteen days. He walked past me. Put that on your roll if you keep one."),
 ('D18.Open.Hunter.01','hunter',"We carry meat to Bhima's fire. We were at the lake for water. A man in gold went into it and did not come up, and the water closed and went flat.", *P),
 ('D18.Open.Hunter.02','hunter',"There is wind in the reeds there, lord. There is none on the water. We did not stay."),
 ('D18.Open.Yudh.05','yudhishthira',"Only my own face. The reeds are moving and the water is not."),
 ('D18.Open.Krishna.04','krishna',"He is holding it still over himself. It is the last thing he commands. Call him.", *P),
 ('D18.Open.Yudh.06','yudhishthira',"Duryodhana. Your brothers are dead, your teachers are dead, the men who fed you are dead, and you are lying under water. Come out.", *P),
 ('D18.Open.Dur.01','duryodhana',"I am not hiding. I am tired. Take the earth, Yudhishthira. There is nobody left on it I wanted to rule it with. I give it to you.", *P),
 ('D18.Open.Yudh.07','yudhishthira',"You cannot give what you do not hold. You would not give five villages when you held it. Come out and fight.", *P),
 ('D18.Open.Yudh.08','yudhishthira',"Choose any one of us, and any weapon. If you win, you are king. I say it before all of them.", *P),
 ('D18.Open.Krishna.05','krishna',"You have done it again. The whole kingdom, on one throw, and he chooses the game. He has spent thirteen years striking an iron Bhima with that mace.", *P),
 ('D18.Open.Dur.02','duryodhana',"The mace. And him. I will have the one who swore.", *P),
])
add('D18.Turn',[
 ('D18.Turn.Dur.01','duryodhana',"Thirteen years, every morning, an iron man with your face. He never once struck back. Strike back.", *P),
 ('D18.Turn.Bhima.01','bhima',"He is faster. I am hitting where he was."),
 ('D18.Turn.Krishna.01','krishna',"Bhima is stronger. Duryodhana is better. Fought by the rule, the better man wins, and then all of it was for nothing.", *P),
 ('D18.Turn.Arjuna.01','arjuna',"He swore something else in that hall. Bhima. Look at me."),
 ('D18.Turn.Bhima.02','bhima',"The thigh he bared to her. I said I would break it. I said it in front of the same men who taught me the rule."),
 ('D18.Turn.Dur.02','duryodhana',"Below the navel. Every one of you saw it. Remember that you saw it.", *P),
 ('D18.Turn.Yudh.01','yudhishthira',"Bhima, take your foot away. He is a king, and he is our kinsman, and he is down. Enough.", *P),
 ('D18.Turn.Krishna.02','krishna',"My brother taught both of them the mace. He is coming with his plough raised and he is right to be angry. I will answer him. That is mine to carry.", *P),
 ('D18.Turn.Dur.03','duryodhana',"I studied, I gave gifts, I ruled the whole earth and stood on the heads of my enemies. My friends have gone ahead of me. You will rule widows and ash. Which of us is to be pitied?", *P),
 ('D18.Turn.Stay.Bhima.01','bhima',"I hated you for thirteen years. I look for it now and my hands are empty. I will sit until the others have gone."),
 ('D18.Turn.Stay.Dur.01','duryodhana',"Sit, then. The iron one never sat down afterwards either. You are the only one of you I ever wanted to fight."),
 ('D18.Turn.Stay.Bhima.02','bhima',"The water is moving again."),
 ('D18.Turn.Away.Bhima.01','bhima',"I have done what I swore. I did not swear to watch."),
 ('D18.Turn.Away.Dur.01','duryodhana',"Duhshasana. Vikarna. Chitrasena. Durmukha. Jalasandha."),
 ('D18.Turn.Away.Bhima.02','bhima',"He is saying their names. I killed every one of them. He has a hundred to say. I kept walking and I could still hear him at the trees."),
])
add('D18.Close',[
 ('D18.Close.Krishna.01','krishna',"Get down, Arjuna. You first. Take the bow and both quivers with you.", *P),
 ('D18.Close.Arjuna.01','arjuna',"Every evening for eighteen days you have got down first."),
 ('D18.Close.Krishna.02','krishna',"Today you first.", *P),
 ('D18.Close.Arjuna.02','arjuna',"The banner. The ape is gone from it.", *P),
 ('D18.Close.Arjuna.03','arjuna',"It is burning. Nothing touched it. The horses, the yoke, the wheels. Krishna, what did that?", *P),
 ('D18.Close.Krishna.03','krishna',"Drona did. Karna did. It was burnt days ago by what they sent at you. It stood because I was sitting on it. The work is finished, so I got down.", *P),
 ('D18.Close.Arjuna.04','arjuna',"I thought I was good at this."),
 ('D18.Close.Krishna.04','krishna',"You were. You were also standing on ash for a week. Both are true. Keep both."),
 ('D18.Close.Bhima.Stay','bhima',"I sat by him until the light went. He did not ask me for water and I did not offer it. I do not know yet what that was."),
 ('D18.Close.Bhima.Away','bhima',"I left him by the water saying his brothers' names. I can still hear it. I think I am going to hear it for a long time."),
 ('D18.Close.Yudh.01','yudhishthira',"Eighteen days. It is won. I have been looking for the word for what we have, and it is not that one."),
 ('D18.Close.Krishna.05','krishna',"Do not sleep in the camp tonight. Come down to the river, the five of you and Satyaki. Leave the tents to the others.", *P),
 ('D18.Close.Arjuna.05','arjuna',"Why? There is nobody left to fight."),
 ('D18.Close.Krishna.06','krishna',"Three of them are still alive, and one is Drona's son. Come to the river."),
])

STRINGS = {
 'D18.Title': 'Water Without Wind', 'D18.Rule': CHAPTER["uniqueRule"],
 'D18.Open.Obj':'Walk out to Shalya','D18.Open.Fallback':'Walk to the car under the white standard',
 'D18.Open.Take':'Take the dart','D18.Open.Throw':'Throw',
 'D18.Open.Search.Obj':'Find who saw Duryodhana','D18.Open.Search.Sub':'Almost nobody is left to ask',
 'D18.Open.Ask':'Ask','D18.Open.Lake.Obj':'Go east to the lake','D18.Open.Look':'Look into the water','D18.Open.Call':'Call him',
 'D18.Open.Voices.3':'Three voices on the field','D18.Open.Voices.2':'Two voices on the field','D18.Open.Voices.0':'No voices. Wind in the reeds.',
 'D18.Turn.Obj':'Duryodhana','D18.Turn.Fallback':'Strike when you are prompted; he will be quicker',
 'D18.Turn.Strike':'Strike','D18.Turn.Brace':'Brace','D18.Turn.Low':'Strike low',
 'D18.Turn.Choice':'He is down, beside the water',
 'D18.Turn.Choice.Stay':'Stay by him','D18.Turn.Choice.Stay.Sub':'Sit down until the others have gone',
 'D18.Turn.Choice.Away':'Walk away','D18.Turn.Choice.Away.Sub':'You swore to break him, not to watch',
 'D18.Close.Obj':'Step down from the car','D18.Close.Fallback':'Krishna has asked you to get down first',
 'D18.Close.Down':'Step down',
 'Speaker.sahadeva':'Sahadeva','Speaker.spearman':'A spearman','Speaker.hunter':'A hunter',
}

LEDGER = [
    ("INV.D18.Water", "invention", "The wounded Kaurava spearman and what he says, the walk through the emptied field with its count of voices, Yudhishthira seeing only his own reflection in the still water, Yudhishthira's and Bhima's reflections on what they have done, the choice of whether Bhima stays beside the fallen Duryodhana or walks away and everything said in either case, and Arjuna's remark that Krishna always stepped down first are original to this game. Bhima setting his foot on Duryodhana's head is in the Shalya Parva and is only referred to by Yudhishthira's rebuke; it is not shown.", "Original", True),
]
PEOPLE = []

"""Day 14 authoring source: The Sun's Edge. Run Tools/content/build.py to emit the runtime JSON.

Lines are (key, speaker, beat, text[, kind, source]). Arjuna's vow to kill Jayadratha before sunset or enter the fire,
Jayadratha placed at the back of Drona's array, Arjuna going round his teacher rather than through him, the horses
failing at midday, Arjuna striking water from the ground and raising a shelter of arrows, Krishna unyoking and watering
the horses and drawing the arrows from them in the middle of the field, Bhurishravas standing over the fallen Satyaki,
Arjuna cutting the raised arm from the side, Bhurishravas's reproach and his sitting down to die, Satyaki killing him
as he sat, the sun covered, Jayadratha looking up, and the shot are from the Drona Parva and are only paraphrased.
What Arjuna does while the horses drink (stay with them, or keep watch at the edge of the water) and the sun-hand count
are inventions (INV.D14.Water).
"""
CHAPTER = {
    "id": "D14", "order": 140, "day": 14, "titleKey": "D14.Title", "timeBlock": "dawn-to-sunset", "perspective": "arjuna",
    "map": "Kurukshetra_Long_Road", "lighting": "D14_Dawn_to_Sunset",
    "uniqueRule": "The sun is the clock; the detour to water the horses is given time.",
    "startBeat": "D14.Open", "next": "D14N", "entersWith": ["Fixed.D13.AbhimanyuFalls"],
    "sourceLedger": ["DrP.D14.Jayadratha", "DrP.D14.Bhurishravas", "INV.D14.Water"],
    "beats": [
 {"id":"D14.Open","objective":"D14.Open.Obj","verbs":["shoot","speak"],"saveAnchor":"D14.Start","fallback":"D14.Open.Fallback","fixedFacts":["Fixed.D14.ArjunaVows"],"completions":[
   {"id":"arrived","next":"D14.Turn","writes":{}}]},
 {"id":"D14.Turn","objective":"D14.Turn.Obj","verbs":["walk","speak"],"saveAnchor":"D14.Turn","fallback":"D14.Turn.Fallback","perspective":"arjuna","completions":[
   {"id":"stayed_with_horses","next":"D14.Close","writes":{"set":{"D14.Water":"stayed_with_horses"}}},
   {"id":"kept_watch","next":"D14.Close","writes":{"set":{"D14.Water":"kept_watch"}}}]},
 {"id":"D14.Close","objective":"D14.Close.Obj","verbs":["shoot","speak"],"saveAnchor":"D14.End","fallback":"D14.Close.Fallback","fixedFacts":["Fixed.D14.BhurishravasFalls","Fixed.D14.JayadrathaFalls"],"completions":[
   {"id":"ended","next":"@end","writes":{}}]}]
}

LINES = []
def add(beat, rows):
    for r in rows: LINES.append((r[0], r[1], beat) + tuple(r[2:]))
P = ('paraphrase', 'Drona Parva, fourteenth day')
add('D14.Open',[
 ('D14.Open.Krishna.01','krishna',"You swore it in front of everyone. Jayadratha before the sun sets, or you walk into a fire. They heard it across the field within the hour.", *P),
 ('D14.Open.Arjuna.01','arjuna',"I meant them to hear it."),
 ('D14.Open.Krishna.02','krishna',"Then they have had all night. He is at the very back, behind everything Drona has, and Drona is in front. That is the sun. Watch it. I will.", *P),
 ('D14.Open.Drona.01','drona',"You do not go past me without fighting me, Arjuna. That has never been allowed.", *P),
 ('D14.Open.Arjuna.02','arjuna',"You are my teacher, not my enemy. If I stop to fight you the sun will set on us both still standing here. I am going round.", *P),
 ('D14.Open.Drona.02','drona',"Round. I did not teach you that."),
 ('D14.Open.Krishna.03','krishna',"He will let it stand. He has others behind him to spend. A hand's breadth gone already."),
 ('D14.Open.Arjuna.03','arjuna',"How many lines is that?"),
 ('D14.Open.Krishna.04','krishna',"I have stopped counting lines. I am counting the sun. It is over our heads."),
 ('D14.Open.Krishna.05','krishna',"Arjuna. The off-side leader is bleeding from the mouth. They have not drunk since before dawn, and they have arrows in them. They will not reach him like this.", *P),
])
add('D14.Turn',[
 ('D14.Turn.Arjuna.01','arjuna',"There is no water on this ground."),
 ('D14.Turn.Krishna.01','krishna',"Then there is none. I am telling you what the horses need. What the ground has is your affair."),
 ('D14.Turn.Arjuna.02','arjuna',"Stand them here."),
 ('D14.Turn.Krishna.02','krishna',"Water. And a roof of arrows to keep the sun and theirs off it. Well. Get down. This cannot be hurried, and I will not hurry it.", *P),
 ('D14.Turn.Arjuna.03','arjuna',"The sun is past the top."),
 ('D14.Turn.Krishna.03','krishna',"I can see where it is. A horse drinks at the pace a horse drinks."),
 ('D14.Turn.Krishna.Stay','krishna',"Hold his head. Lower. Talk to him, it does not matter what you say. This one is in deep."),
 ('D14.Turn.Arjuna.Stay','arjuna',"Easy. Easy. You carried my son's father all morning. Stand."),
 ('D14.Turn.Krishna.Stay2','krishna',"There. It is out. He let you hold him. He does not let me, for this."),
 ('D14.Turn.Arjuna.Watch','arjuna',"I will stand at the edge. They can see four horses out of harness as well as I can."),
 ('D14.Turn.Krishna.Watch','krishna',"Then stand there. I will talk to them myself. They are used to it."),
 ('D14.Turn.Arjuna.Watch2','arjuna',"On foot, and nobody has come within a spear's throw. They are watching a man wash horses."),
 ('D14.Turn.Krishna.04','krishna',"They have rolled. Look at that. In the middle of this. Now they will run.", *P),
 ('D14.Turn.Arjuna.04','arjuna',"How much did that cost?"),
 ('D14.Turn.Krishna.05','krishna',"Two hands of sun. It was the only way to have the rest. Get up."),
])
add('D14.Close',[
 ('D14.Close.Krishna.01','krishna',"Look left. That is Satyaki on the ground. He fought all day to reach you and he has nothing left. Bhurishravas has him by the hair, and the sword is up.", *P),
 ('D14.Close.Arjuna.01','arjuna',"He is fighting another man. He has not looked at me. I cannot."),
 ('D14.Close.Krishna.02','krishna',"Satyaki is your pupil, and he is there because of you. Decide while the arm is still up.", *P),
 ('D14.Close.Bhurishravas.01','bhurishravas',"From the side. While I looked at another man. Who taught you that, Arjuna? Not Drona. Not Indra. Is this what you learned from him?", *P),
 ('D14.Close.Arjuna.02','arjuna',"You stood over a man who could not lift his arm. And where were your rules yesterday, when six of you stood round a boy?", *P),
 ('D14.Close.Krishna.03','krishna',"He has spread his arrows on the ground and sat down on them. He has finished with this. Leave him.", *P),
 ('D14.Close.Krishna.04','krishna',"Satyaki. No. He has sat down. Satyaki!", *P),
 ('D14.Close.Arjuna.03','arjuna',"We all called to him. He did not hear one of us."),
 ('D14.Close.Krishna.05','krishna',"The sun is on the hill. Jayadratha is behind those six and all their men, and he will not come out from them while there is light.", *P),
 ('D14.Close.Arjuna.04','arjuna',"Then I have lost it. There is not time to go through six."),
 ('D14.Close.Krishna.06','krishna',"I am going to cover the sun. They will think it has set. When he stands up to look, do not wait for me to tell you.", *P),
 ('D14.Close.Jayadratha.01','jayadratha',"It is down. It is down! Where is his fire? Let me see him walk into it."),
 ('D14.Close.Krishna.07','krishna',"There is the sun. There is his head.", *P),
 ('D14.Close.Arjuna.05','arjuna',"It was light the whole time."),
 ('D14.Close.Krishna.08','krishna',"It was. You kept your word inside the day. How the day was kept open, I will carry."),
 ('D14.Close.Arjuna.Stay','arjuna',"At noon I held a horse's head while you drew an arrow. That was the only clean thing I did today."),
 ('D14.Close.Arjuna.Watch','arjuna',"At noon I stood guard over a man washing horses, and nobody came. That was the only quiet there was today."),
 ('D14.Close.Krishna.09','krishna',"Hear that. They are not stopping. Drona is lighting torches. Today is not going to end at sunset."),
])

STRINGS = {
 'D14.Title': "The Sun's Edge", 'D14.Rule': CHAPTER["uniqueRule"],
 'D14.Open.Obj':"Reach Jayadratha before sunset",'D14.Open.Fallback':'Loose when a line stands in front of the car. Krishna is counting the sun',
 'D14.Loose':'Loose',
 'D14.Sun.1':'The sun: just up','D14.Sun.2':'The sun: a hand above the trees','D14.Sun.3':'The sun: overhead','D14.Sun.4':'The sun: past the top',
 'D14.Sun.5':'The sun: two hands gone, going down','D14.Sun.6':'The sun: on the hill','D14.Sun.7':'The sun: covered','D14.Sun.8':'The sun: still there',
 'D14.Turn.Obj':"Water the horses",'D14.Turn.Fallback':'Strike the ground. Then let the horses drink. It takes the time it takes',
 'D14.Turn.Strike':'Strike the ground',
 'D14.Turn.Choice.Stay':'Stay with the horses','D14.Turn.Choice.Stay.Sub':'Hold their heads while he draws the arrows',
 'D14.Turn.Choice.Watch':'Keep watch','D14.Turn.Choice.Watch.Sub':'Stand at the edge of the water with the bow',
 'D14.Turn.Hold':'Hold him','D14.Turn.Stand':'Stand watch here',
 'D14.Close.Obj':'Reach Jayadratha before sunset','D14.Close.Fallback':'Loose when Krishna tells you. The sun is nearly on the hill',
}

LEDGER = [
    ("INV.D14.Water", "invention", "The choice of what Arjuna does while the horses drink (holding a horse's head while Krishna draws an arrow, or standing watch at the edge of the water), the count of the sun in hands, and the lines given to Drona, Bhurishravas and Jayadratha are original to this game. The source gives the vow, Jayadratha's place at the rear, Arjuna going round Drona, the exhausted horses, the water struck from the ground and the shelter of arrows, Krishna unyoking, watering and tending the horses on the field, the arm cut from the side, Bhurishravas's reproach and Arjuna's answer, Bhurishravas sitting to die and Satyaki killing him, the covered sun, and Jayadratha's death.", "Original", True),
]
PEOPLE = []

"""Day 13 authoring source: The Circle Closes. Run Tools/content/build.py to emit the runtime JSON.

Lines are (key, speaker, beat, text[, kind, source]). Arjuna drawn south again by the sworn men, Drona's wheel formation,
Yudhishthira asking Abhimanyu because only he of those present knows the way in, Abhimanyu saying he was not taught the
way out, the promise that the others will follow at his back, his driver Sumitra's warning, Jayadratha holding the
brothers at the mouth of the wheel, the many who fight the one inside, Karna cutting his bow from behind, the loss of his
horses and driver, his fighting on with a wheel, his death, and Arjuna's return at dusk to a camp where nobody meets
him are from the Drona Parva and are only paraphrased. The death is not shown. The footman Roha, keeping him alive and
within reach through the turning rings, and the choice of what Abhimanyu sends out by him (a name, or his conch) are
inventions (INV.D13.Roha).
"""
CHAPTER = {
    "id": "D13", "order": 130, "day": 13, "titleKey": "D13.Title", "timeBlock": "morning-to-dusk", "perspective": "abhimanyu", "closingPerspective": "arjuna",
    "map": "Kurukshetra_Wheel", "lighting": "D13_Morning_to_Dusk",
    "uniqueRule": "Concentric moving human patterns; the goal is to keep a connection alive and pass something on.",
    "startBeat": "D13.Open", "next": "D14", "entersWith": ["Fixed.D12.BhagadattaFalls"],
    "sourceLedger": ["DrP.D13.Abhimanyu", "INV.D13.Roha"],
    "beats": [
 {"id":"D13.Open","objective":"D13.Open.Obj","verbs":["speak","walk"],"saveAnchor":"D13.Start","fallback":"D13.Open.Fallback","completions":[
   {"id":"arrived","next":"D13.Turn","writes":{}}]},
 {"id":"D13.Turn","objective":"D13.Turn.Obj","verbs":["walk","speak"],"saveAnchor":"D13.Turn","fallback":"D13.Turn.Fallback","perspective":"abhimanyu","fixedFacts":["Fixed.D13.JayadrathaHoldsTheGate"],"completions":[
   {"id":"passed_a_name","next":"D13.Close","writes":{"set":{"D13.Passed":"passed_a_name"}}},
   {"id":"passed_the_call","next":"D13.Close","writes":{"set":{"D13.Passed":"passed_the_call"}}}]},
 {"id":"D13.Close","objective":"D13.Close.Obj","verbs":["walk","speak"],"saveAnchor":"D13.End","fallback":"D13.Close.Fallback","perspective":"arjuna","fixedFacts":["Fixed.D13.AbhimanyuFalls"],"completions":[
   {"id":"ended","next":"@end","writes":{}}]}]
}

LINES = []
def add(beat, rows):
    for r in rows: LINES.append((r[0], r[1], beat) + tuple(r[2:]))
P = ('paraphrase', 'Drona Parva, thirteenth day')
add('D13.Open',[
 ('D13.Open.Yudhishthira.01','yudhishthira',"They called your father south again at first light, and he went. Now look what Drona has made.", *P),
 ('D13.Open.Bhima.01','bhima',"A wheel. Rings inside rings, and every ring turning. I can break a line. I cannot find where that begins."),
 ('D13.Open.Yudhishthira.02','yudhishthira',"Four people living know the way into it. Three of them are not here. I would not ask you if there were anyone else to ask.", *P),
 ('D13.Open.Abhimanyu.01','abhimanyu',"I know the way in, uncle. My father taught me that much. He had not yet taught me the way out.", *P),
 ('D13.Open.Bhima.02','bhima',"You will not need it. Open it once and we come in at your back, all of us. The way out will be the way we made.", *P),
 ('D13.Open.Abhimanyu.02','abhimanyu',"Then I will open it."),
 ('D13.Open.Sumitra.01','sumitra',"You are sixteen, and that is Drona. Think for the space of a breath before I touch the reins.", *P),
 ('D13.Open.Abhimanyu.03','abhimanyu',"I have thought. Drive, Sumitra.", *P),
 ('D13.Open.Abhimanyu.04','abhimanyu',"Watch the outer ring. There is a place where one man is slow to close on the next. It comes round."),
 ('D13.Open.Abhimanyu.05','abhimanyu',"Now."),
 ('D13.Open.Bhima.03','bhima',"He is in! After him! Close up and..."),
 ('D13.Open.Jayadratha.01','jayadratha',"No further. You four know me. Today you do not pass me.", *P),
 ('D13.Open.Sumitra.02','sumitra',"Do not look round. The ring has shut. There is one car in the gap, and your uncles are on the wrong side of it."),
])
add('D13.Turn',[
 ('D13.Turn.Abhimanyu.01','abhimanyu',"The bow went from behind me. I did not see who. Then the horses. Then Sumitra.", *P),
 ('D13.Turn.Roha.01','roha',"Prince. I ran in behind your wheel. I thought the others were behind me."),
 ('D13.Turn.Abhimanyu.02','abhimanyu',"What is your name?"),
 ('D13.Turn.Roha.02','roha',"Roha. I carry spears for Bhima's line. I am cut, here. I can walk."),
 ('D13.Turn.Abhimanyu.03','abhimanyu',"Then walk where I walk, Roha, and no faster than you can. The slow place comes round in every ring. I will put you out through it."),
 ('D13.Turn.Roha.03','roha',"And you?"),
 ('D13.Turn.Abhimanyu.04','abhimanyu',"I know the way in."),
 ('D13.Turn.Roha.Behind','roha',"Prince. Not so fast."),
 ('D13.Turn.Abhimanyu.05','abhimanyu',"One ring. Stay on my left hand."),
 ('D13.Turn.Abhimanyu.06','abhimanyu',"This is the last. It is wide enough for one, and it will not stay."),
 ('D13.Turn.Roha.04','roha',"Come through with me. It is wide enough if we are quick."),
 ('D13.Turn.Abhimanyu.07','abhimanyu',"They would close it on both of us. They will let a spear-carrier go. Listen. You can take one thing out. I have breath for one."),
 ('D13.Turn.Abhimanyu.Name','abhimanyu',"A name. I know now who cut the bow from behind me. Karna. Say that to my father, and nothing else.", *P),
 ('D13.Turn.Roha.Name','roha',"Karna. From behind. I have it."),
 ('D13.Turn.Abhimanyu.Call','abhimanyu',"My conch. Blow it when you are through, the way I blow it, so my uncles hear I am standing. Then give it to my father."),
 ('D13.Turn.Roha.Call','roha',"Three short and a long. I have heard it every morning."),
 ('D13.Turn.Abhimanyu.08','abhimanyu',"Go."),
 ('D13.Turn.Abhimanyu.09','abhimanyu',"A wheel. That will do.", *P),
])
add('D13.Close',[
 ('D13.Close.Arjuna.01','arjuna',"Nobody is blowing us in. Every evening someone blows us in."),
 ('D13.Close.Krishna.01','krishna',"Get down, Arjuna. Walk the rest."),
 ('D13.Close.Arjuna.02','arjuna',"None of you will look at me. Where is my son? He comes to my wheel before I have stopped. Where is he?", *P),
 ('D13.Close.Yudhishthira.01','yudhishthira',"Drona made the wheel. I asked him to open it, because he knew how. He opened it. We could not follow him in.", *P),
 ('D13.Close.Bhima.01','bhima',"One man held the mouth against four of us for as long as it took. Jayadratha.", *P),
 ('D13.Close.Yudhishthira.02','yudhishthira',"He is dead. They were many, and he was alone, with no bow and no car, and he fought them with a wheel.", *P),
 ('D13.Close.Roha.Name','roha',"He put me out through the last ring. He said to give you one word, and nothing else. Karna. It was Karna who cut the bow, from behind."),
 ('D13.Close.Arjuna.Name','arjuna',"From behind. He used his last breath to tell me a name."),
 ('D13.Close.Roha.Call','roha',"He put me out through the last ring and gave me this. I blew it as he said. Three short and a long."),
 ('D13.Close.Bhima.Call','bhima',"We heard it. We thought he was coming out. We went at Jayadratha until dark because of it."),
 ('D13.Close.Arjuna.Call','arjuna',"I gave him this. I taught him the call. I taught him the way in."),
 ('D13.Close.Arjuna.03','arjuna',"I taught him half. I meant to teach him the rest."),
 ('D13.Close.Krishna.02','krishna',"He was my sister's son. I will not tell you tonight that it is bearable."),
 ('D13.Close.Arjuna.04','arjuna',"Jayadratha held the mouth. Then hear me, all of you. Before the sun sets tomorrow, Jayadratha.", *P),
])

STRINGS = {
 'D13.Title': "The Circle Closes", 'D13.Rule': CHAPTER["uniqueRule"],
 'D13.Open.Obj':"Open the wheel",'D13.Open.Fallback':'Watch the outer ring. Give the word when the slow place comes round in front of you',
 'D13.Open.Prompt':'Now','D13.Open.Wait':'Not yet',
 'D13.Turn.Obj':"Put Roha out through the rings",'D13.Turn.Fallback':'Walk to the slow place in the next ring. Keep Roha within reach',
 'D13.Turn.Behind':'Roha has fallen behind','D13.Turn.Gap':'Through here',
 'D13.Turn.Choice.Name':'Send a name','D13.Turn.Choice.Name.Sub':'Who cut the bow',
 'D13.Turn.Choice.Call':'Send the conch','D13.Turn.Choice.Call.Sub':'So they hear you are standing',
 'D13.Close.Obj':'Walk in','D13.Close.Fallback':'Nobody has come to meet the car. Walk to where your brothers are sitting',
 'D13.Close.Prompt':'Ask',
}

LEDGER = [
    ("INV.D13.Roha", "invention", "The spear-carrier Roha who ran in behind Abhimanyu's wheel, Abhimanyu walking him out through the turning rings, the slow place that comes round in each ring, the choice between sending out the name of the man who cut his bow or his conch, the conch call heard outside, and the lines given to Sumitra, Jayadratha and Roha are original to this game. The source gives the wheel formation, Abhimanyu knowing only the entry, the promise to follow him, the charioteer's warning, Jayadratha holding the brothers at the mouth, Karna cutting the bow from behind, the loss of horses and driver, the wheel taken up as a weapon, the death, Arjuna's return to a silent camp, and his vow against Jayadratha.", "Original", True),
]
PEOPLE = []

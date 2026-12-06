"""Day 15 authoring source: What Was Heard. Run Tools/content/build.py to emit the runtime JSON.

Lines are (key, speaker, beat, text[, kind, source]). Drona's destruction of the Panchalas on the fifteenth morning,
Krishna's counsel that Drona will lay down his bow only on hearing that his son is dead, Arjuna's refusal, Bhima killing
an elephant named Ashvatthama and shouting the name, Drona asking Yudhishthira because he has never lied, Yudhishthira's
answer with "the elephant" said low, his car (which had always ridden clear of the ground) settling onto the earth, Drona
laying down his arms and sitting, Dhrishtadyumna killing him while Arjuna cries to bring him alive, and Arjuna's anger
afterward are from the Drona Parva and are only paraphrased. The killing is not shown. The conch-blowers ordered to cover
the answer, the mahout, hearing the one sentence again from three places, and what Yudhishthira does with it at the
evening roll are inventions (INV.D15.Ears). Indrasena is the king's driver in the source; his lines are invented.
"""
CHAPTER = {
    "id": "D15", "order": 150, "day": 15, "titleKey": "D15.Title", "timeBlock": "morning-to-dusk", "perspective": "yudhishthira",
    "map": "Kurukshetra_Between_Two_Cars", "lighting": "D15_Morning_to_Dusk",
    "uniqueRule": "What each listener can hear differs, and the player hears why.",
    "startBeat": "D15.Open", "next": "D16", "entersWith": ["Fixed.D14N.KarnaSpendsTheDart"],
    "sourceLedger": ["DrP.D15.Ashvatthama", "INV.D15.Ears"],
    "beats": [
 {"id":"D15.Open","objective":"D15.Open.Obj","verbs":["walk","speak"],"saveAnchor":"D15.Start","fallback":"D15.Open.Fallback","completions":[
   {"id":"arrived","next":"D15.Turn","writes":{}}]},
 {"id":"D15.Turn","objective":"D15.Turn.Obj","verbs":["speak","walk"],"saveAnchor":"D15.Turn","fallback":"D15.Turn.Fallback","fixedFacts":["Fixed.D15.YudhishthiraSpeaks","Fixed.D15.DronaFalls"],"completions":[
   {"id":"heard","next":"D15.Close","writes":{}}]},
 {"id":"D15.Close","objective":"D15.Close.Obj","verbs":["walk","speak"],"saveAnchor":"D15.End","fallback":"D15.Close.Fallback","completions":[
   {"id":"owned_it_aloud","next":"@end","writes":{"set":{"D15.Afterward":"owned_it_aloud"}}},
   {"id":"carried_it_alone","next":"@end","writes":{"set":{"D15.Afterward":"carried_it_alone"}}}]}]
}

LINES = []
def add(beat, rows):
    for r in rows: LINES.append((r[0], r[1], beat) + tuple(r[2:]))
P = ('paraphrase', 'Drona Parva, fifteenth day')
add('D15.Open',[
 ('D15.Open.Krishna.01','krishna',"Drona will not be beaten while he holds a bow. He has told us himself what would make him put it down: word that his son is dead, from a mouth he trusts.", *P),
 ('D15.Open.Arjuna.01','arjuna',"No. He taught me how to hold one. I will not have him brought down with a lie.", *P),
 ('D15.Open.Bhima.01','bhima',"There is an elephant in the Malava line called Ashvatthama. I will kill it. Then it is not a lie when I shout it.", *P),
 ('D15.Open.Yudh.01','yudhishthira',"It will be a lie when he hears it."),
 ('D15.Open.Krishna.02','krishna',"He will not believe Bhima. He will ask you, because in all your life he has never caught you in one. If he fights like this until evening there will be no army left for the truth to belong to.", *P),
 ('D15.Open.Yudh.02','yudhishthira',"You are asking me for six words."),
 ('D15.Open.Krishna.03','krishna',"I am asking you for four. Say the other two however you can."),
 ('D15.Open.Conch.01','conchman',"Kesava's order, lord. When you open your mouth to answer the teacher, we blow, and we do not stop until you have closed it."),
 ('D15.Open.Yudh.03','yudhishthira',"Then you will not hear what I say."),
 ('D15.Open.Conch.02','conchman',"No, lord. I think that is the order."),
 ('D15.Open.Bhima.02','bhima',"Ashvatthama is dead! Drona! Do you hear it? Ashvatthama is dead!", *P),
 ('D15.Open.Mahout.01','mahout',"He was nineteen, lord. He would take cane from a child's hand. It was his name before it was any use to anyone."),
 ('D15.Open.Yudh.04','yudhishthira',"I know whose name it is."),
 ('D15.Open.Indra.01','indrasena',"Mind the step, lord. It stands higher than a car's should. Fourteen years I have driven you, and these wheels have never once cut a rut.", *P),
 ('D15.Open.Yudh.05','yudhishthira',"Take me out between the lines, Indrasena. Slowly."),
])
add('D15.Turn',[
 ('D15.Turn.Drona.01','drona',"Yudhishthira! Bhima shouts that my son is dead. I will not take it from Bhima. I will take it from you, because you have not lied since you could speak. Is Ashvatthama dead?", *P),
 ('D15.Turn.Yudh.Says','yudhishthira',"Ashvatthama is dead.", *P),
 ('D15.Turn.Yudh.Rest','yudhishthira',"The elephant.", *P),
 ('D15.Turn.Drona.02','drona',"Ashvatthama is dead. You said it. Then there is nothing left on this field that I was fighting for.", *P),
 ('D15.Turn.Conch.03','conchman',"Did he say it? His mouth moved twice."),
 ('D15.Turn.Conch.04','conchman',"I was blowing. So were you. Ask me nothing, and I will ask you nothing."),
 ('D15.Turn.Indra.02','indrasena',"Ashvatthama is dead. The elephant. I heard all of it, lord. You said the second part to the floor of the car."),
 ('D15.Turn.Indra.03','indrasena',"Lord. The wheels. We are on the ground.", *P),
 ('D15.Turn.Yudh.01','yudhishthira',"Yes. I felt it."),
 ('D15.Turn.Arjuna.01','arjuna',"Alive! Dhrishtadyumna, bring the teacher alive! He has put it down! He is sitting!", *P),
 ('D15.Turn.Yudh.02','yudhishthira',"He will not hear you either."),
])
add('D15.Close',[
 ('D15.Close.Arjuna.01','arjuna',"He asked you because you were the one man on this field he could ask. I would rather we had lost.", *P),
 ('D15.Close.Krishna.01','krishna',"He is angry at the right man and the wrong one. I asked for it. Let him be angry at me too."),
 ('D15.Close.Indra.01','indrasena',"I have cleaned the wheels twice, lord. Nothing is broken. It will not lift."),
 ('D15.Close.Yudh.01','yudhishthira',"No. It will not."),
 ('D15.Close.Yudh.Own','yudhishthira',"Write it as it was. Drona asked me if his son was dead. I said he was. I said \"the elephant\" so that afterward I could tell myself I had said it. Nobody heard it who needed to. Put my name beside that."),
 ('D15.Close.Arjuna.Own','arjuna',"That does not mend it."),
 ('D15.Close.Yudh.Own.02','yudhishthira',"It is not for mending. It is so that no one in this camp has to guess."),
 ('D15.Close.Yudh.Alone','yudhishthira',"Write that Drona laid down his bow and was killed. That is what happened."),
 ('D15.Close.Indra.Alone','indrasena',"And the rest, lord?"),
 ('D15.Close.Yudh.Alone.02','yudhishthira',"The rest is in the wheels. I will ride on it every day. That is where it is written."),
 ('D15.Close.Krishna.02','krishna',"Listen. That is Ashvatthama. Someone has told him how.", *P),
])

STRINGS = {
 'D15.Title': 'What Was Heard', 'D15.Rule': CHAPTER["uniqueRule"],
 'D15.Open.Obj':'Go to your car','D15.Open.Fallback':'Walk to the marker. Stop where people are speaking and listen',
 'D15.Listen':'Listen',
 'D15.Turn.Obj':'Drona is waiting for your answer','D15.Turn.Fallback':'Answer him',
 'D15.Turn.Answer':'Answer him','D15.Turn.Rest':'Say the rest',
 'D15.Ear.Drona':'What reached Drona','D15.Ear.Conch':'What reached the conch-blowers','D15.Ear.Indra':'What reached your driver',
 'D15.Ear.Drona.Sub':'Twenty paces, and the conches','D15.Ear.Conch.Sub':'Their own breath','D15.Ear.Indra.Sub':'An arm\'s length',
 'D15.Turn.Down.Obj':'Get down and go to him','D15.Turn.Down.Fallback':'Walk toward Drona\'s car',
 'D15.Close.Obj':'Go back to your car','D15.Close.Fallback':'Walk to the car',
 'D15.Close.Choice.Own':'Say all of it at the roll','D15.Close.Choice.Own.Sub':'Aloud, in your own voice, with your name beside it',
 'D15.Close.Choice.Alone':'Let the roll read as it reads','D15.Close.Choice.Alone.Sub':'Carry the rest yourself',
}

LEDGER = [
    ("INV.D15.Ears", "invention", "The conch-blowers ordered to cover Yudhishthira's answer, the mahout of the elephant Ashvatthama, hearing the one sentence again from Drona's car, from the conches and from the driver's seat, the lines given to Indrasena, and Yudhishthira's choice at the evening roll (saying all of it aloud, or letting the roll stand and carrying it) are original to this game. The source gives Krishna's counsel, Arjuna's refusal, Bhima and the elephant, Drona's question, the answer with 'the elephant' said indistinctly, the car touching the earth, Drona laying down his arms, his killing by Dhrishtadyumna, and Arjuna's reproach.", "Original", True),
]
PEOPLE = []

"""Aftermath 1 authoring source: Who Is Left to Tell It. Run Tools/content/build.py to emit the runtime JSON.

Lines are (key, speaker, beat, text[, kind, source]). Ashvatthama entering the sleeping camp at night with Kripa and
Kritavarma holding the gate, Dhrishtadyumna killed unarmed in his bed, Shikhandi and the five sons of Draupadi killed,
Dhrishtadyumna's driver escaping to carry the news, the five brothers alive because they slept by the river, the women
coming to the field, the water rites, Kunti asking that water be poured for Karna as her first-born, and Yudhishthira's
memory of Karna's feet in the dice hall are from the Sauptika, Stri and Shanti Parvas and are only paraphrased. The raid
itself is not shown. Ila, her roll, her brother Vasu and his line, the objects she enters by, whether she closes a line on
Arjuna's word, and everything said at the rope line are inventions (INV.A01.Roll).
"""
CHAPTER = {
    "id": "A01", "order": 190, "day": 19, "titleKey": "A01.Title", "timeBlock": "dawn-to-noon", "perspective": "ila",
    "map": "The_Rope_Line_and_the_Riverbank", "lighting": "A01_Dawn_to_Noon",
    "uniqueRule": "Complete the roll from names, objects and testimony gathered across the campaign.",
    "startBeat": "A01.Open", "next": "A02", "entersWith": ["Fixed.D18.ChariotBurns"],
    "sourceLedger": ["SaP.Raid", "StP.Lament", "StP.Karna", "INV.A01.Roll"],
    "beats": [
 {"id":"A01.Open","objective":"A01.Open.Obj","verbs":["walk","listen","enter"],"saveAnchor":"A01.Start","fallback":"A01.Open.Fallback","fixedFacts":["Fixed.A01.NightRaid"],"completions":[
   {"id":"arrived","next":"A01.Turn","writes":{}}]},
 {"id":"A01.Turn","objective":"A01.Turn.Obj","verbs":["listen","choose"],"saveAnchor":"A01.Turn","fallback":"A01.Turn.Fallback","completions":[
   {"id":"left_open","next":"A01.Close","writes":{"set":{"A01.OpenEntry":"left_open"}}},
   {"id":"closed_on_testimony","requires":{"promise":"Promise.Bells","is":"Fulfilled"},"next":"A01.Close","writes":{"set":{"A01.OpenEntry":"closed_on_testimony"}}}]},
 {"id":"A01.Close","objective":"A01.Close.Obj","verbs":["walk","pour"],"saveAnchor":"A01.End","fallback":"A01.Close.Fallback","perspective":"arjuna","fixedFacts":["Fixed.A01.KarnaRevealed"],"completions":[
   {"id":"ended","next":"@end","writes":{}}]}]
}

LINES = []
def add(beat, rows):
    for r in rows: LINES.append((r[0], r[1], beat) + tuple(r[2:]))
S = ('paraphrase', 'Sauptika Parva')
W = ('paraphrase', 'Stri Parva')
add('A01.Open',[
 ('A01.Open.Ila.01','ila',"I slept at the rope with the roll under my head, the way I have every night. That is the only reason there is a roll."),
 ('A01.Open.Driver.01','driver',"You keep the names. Then write. I drove Dhrishtadyumna for eighteen days and I am the one who got out.", *S),
 ('A01.Open.Driver.02','driver',"Drona's son came in after midnight. Kripa and Kritavarma stood at the gate with fire and cut down whoever ran for it.", *S),
 ('A01.Open.Ila.02','ila',"Slowly. One name, then how, then who saw. That is how it goes on the roll."),
 ('A01.Open.Driver.03','driver',"Dhrishtadyumna. In his bed. He asked for a weapon, to die holding one, and he was not given it. I saw. I was at the tent flap.", *S),
 ('A01.Open.Ila.03','ila',"Commander of the army. Entered on your word. Show me the rest; I will not write what I have not stood beside."),
 ('A01.Open.Ila.04','ila',"Shikhandi's helmet. He had taken it off to sleep. Eighteen days he never took it off."),
 ('A01.Open.Driver.04','driver',"He woke and fought. He was cut in two with one stroke. Write that he was awake.", *S),
 ('A01.Open.Ila.05','ila',"Five practice bows, strung. Five beds. I do not need you to tell me whose."),
 ('A01.Open.Driver.05','driver',"Draupadi's sons. One for each of the brothers. They came out of the tent toward the noise. They were boys.", *S),
 ('A01.Open.Ila.06','ila',"I am writing five lines. I will not write one line that says five."),
 ('A01.Open.Ila.07','ila',"The horse lines. My brother slept here, by the grey with the bells. The thread is cut. The bells are here. He is not."),
 ('A01.Open.Driver.06','driver',"Nobody saw the horse lines. It was dark and there was fire behind us. I am sorry. I have nothing for that one."),
 ('A01.Open.Ila.08','ila',"Then I have a bell again. I had a bell on the first day, too."),
])
add('A01.Turn',[
 ('A01.Turn.Ila.01','ila',"The women are coming onto the field. They are looking for faces. I am the only one here with a list.", *W),
 ('A01.Turn.Arjuna.01','arjuna',"Ila. We slept at the river. Krishna told us to, and did not say why. I walked the camp at first light."),
 ('A01.Turn.Ila.02','ila',"One line is open. Vasu, rider, of the Matsya horse. Thread cut, bells found, no witness."),
 ('A01.Turn.Arjuna.02','arjuna',"I saw him. Between the horse lines and the gate, face down, with the cut thread wound round his hand. He was going for the horses, not away from them."),
 ('A01.Turn.Arjuna.03','arjuna',"Others had carried him to the pyres before you woke. There is only my word that it was him."),
 ('A01.Turn.Ila.Kept','ila',"On the first day you went past the channel yourself and came back with his answer. You could have sent a boy. Your word has been on this roll before, and it held."),
 ('A01.Turn.Ila.NotKept','ila',"On the first day I asked you for his answer and what came back to me was not yours. I do not close a line on a bell. I do not close it on a word I have not been able to weigh."),
 ('A01.Turn.Closed.Ila.01','ila',"Vasu, rider. Fallen in the night, going toward the horses. Seen by Arjuna. Closed."),
 ('A01.Turn.Closed.Ila.02','ila',"He tied nine bells on that horse. He told me seven so I would stop counting them. Write it your way and I will remember it mine."),
 ('A01.Turn.Open.Ila.01','ila',"I believe you. I am still leaving it open. A closed line means somebody stood beside him, and I did not."),
 ('A01.Turn.Open.Ila.02','ila',"Every roll I have kept has one open line at the end. People think that is a mistake in the keeping. It is the keeping."),
 ('A01.Turn.Arjuna.04','arjuna',"They are calling us to the water. Bring the roll. There will be names said there that are not on it."),
])
add('A01.Close',[
 ('A01.Close.Yudh.01','yudhishthira',"We pour for our dead in order. Fathers, teachers, sons. Say them and pour.", *W),
 ('A01.Close.Arjuna.01','arjuna',"Abhimanyu. Iravan. Ghatotkacha, for Bhima, whose hands are shaking. Drona, who taught me the count."),
 ('A01.Close.Kunti.01','kunti',"One more. Pour for Karna.", *W),
 ('A01.Close.Yudh.02','yudhishthira',"Mother, he was Radha's son, a driver's son. His own will pour for him."),
 ('A01.Close.Kunti.02','kunti',"He was my son. Before any of you. I was a girl, and I set him on the river in a basket, and I have watched him across every hall since. He was your eldest brother.", *W),
 ('A01.Close.Arjuna.02','arjuna',"I waited for him to lift a wheel. I asked Krishna if I should wait longer."),
 ('A01.Close.Yudh.03','yudhishthira',"In the dice hall I looked at his feet while he was insulting us, and my anger went out, and I did not know why. They were your feet, mother.", 'paraphrase', 'Shanti Parva'),
 ('A01.Close.Kunti.03','kunti',"He knew. I told him before the first day. He gave me four of you and kept the fifth for himself. He meant you, Arjuna.", 'paraphrase', 'Udyoga Parva'),
 ('A01.Close.Krishna.01','krishna',"I knew too. I offered him the throne and all of you behind it, and he said no, and asked me not to tell you. I kept his word for him. Be angry at me afterwards. Pour first.", 'paraphrase', 'Udyoga Parva'),
 ('A01.Close.Arjuna.03','arjuna',"Karna. Son of Kunti. My brother."),
 ('A01.Close.Ila.Closed','ila',"Karna. I had him as commander, across the field. I am writing him again, on this side. Under Vasu."),
 ('A01.Close.Ila.Open','ila',"Karna. I had him as commander, across the field. I am writing him again, on this side. Above the open line."),
 ('A01.Close.Arjuna.04','arjuna',"How many names is it?"),
 ('A01.Close.Ila.Last','ila',"I stopped counting on the tenth day. I only write them. Somebody after me can count."),
])

STRINGS = {
 'A01.Title': 'Who Is Left to Tell It', 'A01.Rule': CHAPTER["uniqueRule"],
 'A01.Open.Obj':'Walk the camp with the driver','A01.Open.Fallback':'Follow the smoke: the commander\'s tent, the boys\' tent, the horse lines',
 'A01.Open.Hear':'Hear him','A01.Open.Enter':'Enter it on the roll','A01.Open.Look':'Look',
 'A01.Open.Sub.1':'The commander\'s tent','A01.Open.Sub.2':'The helmet by the lane','A01.Open.Sub.3':'The boys\' tent','A01.Open.Sub.4':'The horse lines',
 'A01.Open.Entered':'Entered on the roll','A01.Open.NotEntered':'Not entered: no witness',
 'A01.Turn.Obj':'One line is open','A01.Turn.Fallback':'Arjuna is coming up from the river',
 'A01.Turn.Choice':'Vasu, rider. Thread cut, bells found.',
 'A01.Turn.Choice.Close':'Close the line','A01.Turn.Choice.Close.Sub':'On Arjuna\'s word alone',
 'A01.Turn.Choice.Open':'Leave it open','A01.Turn.Choice.Open.Sub':'Nobody you trust stood beside him',
 'A01.Close.Obj':'Go down to the water','A01.Close.Fallback':'Your brothers are standing in the river',
 'A01.Close.Pour':'Pour','A01.Close.PourKarna':'Pour for Karna',
 'Speaker.driver':'The driver','Speaker.kunti':'Kunti',
}

LEDGER = [
    ("INV.A01.Roll", "invention", "Ila surviving the night at the rope line with the roll, her walk through the burnt camp entering the dead by testimony and by objects (the helmet, the five strung practice bows, the cut thread of bells), her brother Vasu's unwitnessed death at the horse lines, Arjuna's account of finding him, whether Ila closes the line on Arjuna's word and the dependence of that on the Day 1 promise, Ila writing Karna's name a second time, and all dialogue at the rope line. The epic's driver of Dhrishtadyumna does carry the news; his words here are paraphrase only where marked.", "Original to this game", True),
]
PEOPLE = []

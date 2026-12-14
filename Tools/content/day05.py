"""Day 5 authoring source: The Empty Bench. Run Tools/content/build.py to emit the runtime JSON.

Lines are (key, speaker, beat, text[, kind, source]). Bhurishravas killing the ten sons of Satyaki, his fight with Satyaki
and Bhima taking Satyaki up on his car are from the Bhishma Parva and are only paraphrased. The bench, the sons' names
and talk, their mother Sudha, the youngest Chitra, the three calls and the order of the news are inventions (INV.D05.Bench).
"""
CHAPTER = {
    "id": "D05", "order": 50, "day": 5, "titleKey": "D05.Title", "timeBlock": "dawn-to-dusk", "perspective": "satyaki",
    "map": "Kurukshetra_VrishniFires+Field_Right", "lighting": "D05_Clear_to_Dusk",
    "uniqueRule": "Simultaneous calls: the order you answer them in is remembered.",
    "startBeat": "D05.Open", "next": "D06", "entersWith": ["Fixed.D04.GhatotkachaRoutsKauravas"],
    "sourceLedger": ["BhP.D05.Bhurishravas", "INV.D05.Bench"],
    "beats": [
 {"id":"D05.Open","objective":"D05.Open.Obj","verbs":["walk","speak"],"saveAnchor":"D05.Start","fallback":"D05.Open.Fallback","completions":[
   {"id":"promised_horses","next":"D05.Calls","writes":{"facts":["D05.Promised.Horses"]}},
   {"id":"no_promise","optional":True,"next":"D05.Calls","writes":{}}]},
 {"id":"D05.Calls","objective":"D05.Calls.Obj","verbs":["walk","answer","brace","evade","strike"],"saveAnchor":"D05.Calls","fallback":"D05.Calls.Fallback",
  "fixedFacts":["Fixed.D05.SatyakiSonsFall"],"completions":[
   {"id":"sons_first","next":"D05.Bench","writes":{"set":{"D05.CallOrder":"sons_first"}}},
   {"id":"line_first","next":"D05.Bench","writes":{"set":{"D05.CallOrder":"line_first"}}},
   {"id":"runner_first","next":"D05.Bench","writes":{"set":{"D05.CallOrder":"runner_first"}}}]},
 {"id":"D05.Bench","objective":"D05.Bench.Obj","verbs":["walk","speak"],"saveAnchor":"D05.End","completions":[
   {"id":"mother_first","next":"@end","writes":{"set":{"D05.NewsFirst":"mother_first"}}},
   {"id":"youngest_first","next":"@end","writes":{"set":{"D05.NewsFirst":"youngest_first"}}}]}]
}

LINES = []
def add(beat, rows):
    for r in rows: LINES.append((r[0], r[1], beat) + tuple(r[2:]))
add('D05.Open',[
 ('D05.Open.Son.01','son1',"Move up. You take the space of two, and you eat for three."),
 ('D05.Open.Son.02','son2',"I am the eldest. The end of the bench is mine, and so is the ladle."),
 ('D05.Open.Son.03','son3',"Father! Tell him the bench was cut for ten, and that ten means all of us."),
 ('D05.Open.Satyaki.01','satyaki',"I cut it myself, from one plank, and I measured it against your mother's patience. It holds ten."),
 ('D05.Open.Sudha.01','sudha',"It holds ten who sit still. I have never once seen that."),
 ('D05.Open.Son.04','son2',"Bhurishravas is on their right today. His father and yours have hated each other since before we were born."),
 ('D05.Open.Satyaki.02','satyaki',"Since before I was. That is my quarrel, and it is older than any of you. Leave it where it lies."),
 ('D05.Open.Son.05','son1',"We are your sons. It lies with us."),
 ('D05.Open.Chitra.01','chitra',"I am not allowed on the bench, because I am not allowed on the field."),
 ('D05.Open.Chitra.02','chitra',"Father, when you come back, may I water the horses? All four. By myself."),
 ('D05.Open.Satyaki.Yes','satyaki',"All four, by yourself. At dusk. I promise it."),
 ('D05.Open.Satyaki.No','satyaki',"Ask me at dusk. I do not promise things in the morning."),
 ('D05.Open.Chitra.03','chitra',"Then I will keep the bench until they come back."),
])
add('D05.Calls',[
 ('D05.Calls.Satyaki.01','satyaki',"Three calls at once. The boys' horn on the right. My own line's drum on the left. A runner behind me, shouting my name."),
 ('D05.Calls.Line.01','vcaptain',"Lord, the line is thin here. Stand with us a moment and it will hold."),
 ('D05.Calls.Line.Late','vcaptain',"We held without you, lord. It cost us. It held."),
 ('D05.Calls.Runner.01','runner',"From Bhima: Bhurishravas has come across with his whole division. He is asking for you by name."),
 ('D05.Calls.Runner.Late','runner',"From Bhima, lord. I have been shouting it at your back. Bhurishravas is across."),
 ('D05.Calls.Son.01','son2',"Father, he has called us out. All ten, by name, one after another. We have answered."),
 ('D05.Calls.Son.Late','son2',"You came. We had already answered him, Father. We could not wait to ask."),
 ('D05.Calls.Satyaki.02','satyaki',"Come back behind me. That is an order from your commander, not your father."),
 ('D05.Calls.Son.02','son1',"He named us. A Vrishni who is named goes."),
 ('D05.Calls.Bhuri.01','bhurishravas',"Ten sons, Satyaki. Count them with me.",'paraphrase','Bhishma Parva, fifth day: Bhurishravas kills the ten sons of Satyaki'),
 ('D05.Calls.Satyaki.03','satyaki',"Bhurishravas! Turn round. It was me you wanted."),
 ('D05.Calls.Bhuri.02','bhurishravas',"It was. I have you now as I wanted you: on foot, with nothing behind you."),
 ('D05.Calls.Bhima.01','bhima',"Up. Up on my car, Satyaki. Not today, and not like this.",'paraphrase','Bhishma Parva, fifth day: Bhima takes Satyaki up on his car'),
 ('D05.Calls.Satyaki.04','satyaki',"Ten. I counted them. Ten."),
])
add('D05.Bench',[
 ('D05.Bench.Satyaki.01','satyaki',"The bench. She has set ten bowls on it."),
 ('D05.Bench.Sudha.01','sudha',"You are walking as you walked when your father died. Say it to me standing."),
 ('D05.Bench.Satyaki.Sudha','satyaki',"All ten. Bhurishravas named them, and they went. I was not there in time."),
 ('D05.Bench.Sudha.02','sudha',"Then I will take the bowls in myself. Nobody else is to touch them."),
 ('D05.Bench.Sudha.Second','sudha',"He told me before you did. He said it very carefully. I will take the bowls in myself."),
 ('D05.Bench.Chitra.01','chitra',"I kept the bench. Nobody sat on it. Where are they?"),
 ('D05.Bench.Satyaki.Chitra','satyaki',"They are not coming back to it. None of them. You are my eldest now."),
 ('D05.Bench.Chitra.02','chitra',"Then it is too long. It was cut for ten."),
 ('D05.Bench.Chitra.Second','chitra',"Mother is carrying the bowls in. So I know. You need not say it, Father."),
 ('D05.Bench.Chitra.Horses','chitra',"May I still water the horses?"),
 ('D05.Bench.Satyaki.Horses','satyaki',"All four. By yourself. I said so this morning."),
 ('D05.Bench.Satyaki.NoHorses','satyaki',"Yes. Come. We will do it together tonight."),
])

STRINGS = {
 'D05.Title': 'The Empty Bench', 'D05.Rule': CHAPTER["uniqueRule"],
 'D05.Open.Obj':'Satyaki: go to the bench by the cooking fire','D05.Open.Fallback':'Ten sons on one plank, east of the rope line',
 'D05.Calls.Obj':'Three calls. Who will you reach first?','D05.Calls.Fallback':'The horn is on the right, the drum on the left, the runner behind. The order is remembered',
 'D05.Calls.Obj.Next':'Answer the next call','D05.Calls.Obj.Bhuri':'Face Bhurishravas',
 'D05.Calls.Sons':'Sons · conch',
 'D05.Calls.Line':'Line · drum',
 'D05.Calls.Runner':'Runner · bell',
 'D05.Calls.Locate':'Locate a call',
 'D05.Calls.Next':'Next call',
 'D05.Calls.Hide':'Hide marker',
 'D05.Bench.Obj':'Go home to the bench','D05.Bench.Obj.Other':'Now tell the other',
 'D05.Open.Choice.Yes':'Promise him the horses at dusk.','D05.Open.Choice.No':'Make no promise this morning.',
 'D05.Bench.Choice.Mother':'Go to Sudha first.','D05.Bench.Choice.Mother.Note':'She will have heard it from you.',
 'D05.Bench.Choice.Youngest':'Go to Chitra first.','D05.Bench.Choice.Youngest.Note':'He will have heard it from you.',
 'Person.Satyaki':'Satyaki of the Vrishnis','Person.Bhurishravas':'Bhurishravas, son of Somadatta',
}

LEDGER = [
    ("INV.D05.Bench", "invention", "The bench, the sons' talk, Sudha, Chitra, the three calls, the promise of the horses and the order of the news are original to this game.", "Original", True),
]
PEOPLE = []

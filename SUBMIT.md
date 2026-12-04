# Submission

## Members
### Member 1
- Name: Minas Konstantinos
- Academic ID: ics21047


## Σύντομη περιγραφή υλοποίησης
To project διαθετει git repo το οποιο διαθετει 2 branches(main, Step4)
Το main branch διαθετει την υλοποιηση ολου μεχρι το Step3 καθως και 10% bonus
To Step4 branch διαθετει την υλοποιση του Step4 και υποστηριζει ολα τα ζητουμενα της εργασιας.
Λογω πολυπλοκοτητας του Step4 , εξηγω λιγο την υλοποιση παρακατω.

Step4 implementation
---------------------
Χρησιμοποιειται ενα global lock σε συναρτησεις που κανουν lookup και διασχισει καθως 
και συναρτησεις που δημιουργουνε , διαγραφουν και ονομαζουν/μετακινουνε nodes.
Ετσι αμα ενα thread κανει καποια ενεργεια που μεταβαλει τον κομβο(οχι τα δεδομενα αρχειων)
δηλαδη δημιουργια, καταστροφη ,μετονομασια/μετακινηση,αλλαγη δικαιωματων/χρηστη/ομαδας 
μπλοκαρετε η διασχιση και lookup καθως και το αντιστροφο.d
Αφου γινει το κλειδωμα του καθολικου οταν γινετε προσπελαση σε καποιον κομβο γινεται 
κλειδωμα του πρωσοπικου rwmutex(read or write).
Οταν απαιτειται κλειδωμα και του καθολικου και προσωπικου κλειδωματος τοτε κλειδωνεται παντα 
το καθολικο ωστε να μην συμβει deadlock.

Για διαβασμα και εγγραφη στα δεδομενα των αρχειων(και καποια ασημαντα matadata) απλα γινεται η χρηση των προσωπικων 
rwmutex των κομβων.

Επισης καθως το background job χρησιμοποιει το καθωλικο κλειδωμα καθως περιεχει διασχιση κομβων.
Τελος η μεταγλωτιση ειναι επιτυχης και το test script test-multiple.sh εκτελειται επιτυχως.

Συναρτησεις -- Λειτουργιες
--------------------------
getattr -- lookup(getnodebypath)(global),read metadata
readlink -- lookup(global), read link data
readdir -- lookup, read link data, διασχιση -- needs global lock
mknod -- node creation -- needs global lock
mkdir -- node creation -- needs global lock
unlink, symlink, rename, link -- lookup, node movement, node creation -- needs global lock
rmdir -- lookup , node destruction -- needs global lock
chmod, chown -- lookup, writing important node metadata -- needs global lock
utimens -- lookup(global), writing secondary node data
truncate -- lookup(global) , writing file data
open -- lookup , writing important metadata -- needs global lock
create -- mknod, open, unlink -- needs global lock
read -- read file data and secondary metadata
write -- write file data and secondary metadata
release -- node destruction -- needs global lock
 



***Προσθεσα επισης καποια τσεκ για edje cases σε σημεια οπως παραδειγμα μετακινησης κομβου 
οπου ο προορισμος και προελευση ειναι ιδια καθως εκει μπορει να δημιουργηθει deadlock



Performance Test(2 Tests)
------------------------------
Multithreaded -- Singlethreaded
--------------1st Test/Multi--------------------
real	0m6.387s
user	0m0.981s
sys	0m2.162s
--------------1st Test/Single--------------------
real	0m6.751s
user	0m1.132s
sys	0m2.541s
-----------------2nd Test/Multi--------------------
real	0m6.658s
user	0m1.105s
sys	0m2.457s
-----------------2nd Test/Single-------------------
real	0m6.762s
utiser	0m1.149s
sys	0m2.483s

************The program also passes the test with thread sanitizer but i had to remove the background job
to collect statistics since it creates a problem with FUSE daemonization

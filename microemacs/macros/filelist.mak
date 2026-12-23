##-*- makefile -*-############################################################
#
# Copyright (C) 2005-2025 JASSPA (www.jasspa.com).
#
# This is part of JASSPA's MicroEmacs, see the LICENSE file for licensing and
# copying information.
#
# Synopsis:    Installation Makefile
# Authors:     Jon Green & Steven Phillips
#
##############################################################################
#
# Basic macros to release
#
# EMFS:sh=ls *.emf
EMFS=	2dos.emf	2mac.emf	2unix.emf	2win.emf	\
	abbrev.emf	abbrlist.emf	aichat.emf	aix.emf	\
	arkanoid.emf	\
	balls.emf	bintools.emf	bookmark.emf	brag.emf	\
	buffinit.emf	\
	calc.emf	cc.emf		cfind.emf	cmacros.emf	\
	codepage.emf	collapse.emf	comment.emf	\
	cpascii.emf	cpcp1250.emf	cpcp1251.emf	cpcp1252.emf	\
	cpcp1253.emf	cpcp1254.emf	cpcp437.emf	cpcp850.emf	\
	cpcp866.emf	cpiso1.emf	cpiso15.emf	cpiso16.emf	\
	cpiso2.emf	cpiso5.emf	cpiso7.emf	cpiso9.emf	\
	cpkoi8f.emf	crosswd.emf	\
	crtappln.emf	ctags.emf	cvs.emf		cygwin.emf	\
	darwin.emf	diffline.emf    dmf.emf		docmacro.emf	\
	docutl.emf	dos.emf		draw.emf	\
	ehftools.emf	emftags.emf	encodutl.emf	etfinsrt.emf	\
	fahtzee.emf	fattrib.emf	favorite.emf	fileopen.emf	\
	filetool.emf	filetype.emf	find.emf	fold.emf	\
	format.emf	freebsd.emf	ftp.emf		\
	games.emf	gdiff.emf	gentagsc.emf	gentags.emf	\
	git.emf		hearts.emf	\
	hkada.emf	hkadoc.emf	hkapache.emf	hkapt.emf	\
	hkasm.emf	\
	hkasn1.emf	hkasp.emf	hkautoit.emf	hkawk.emf	\
	hkbat.emf	hkbibtex.emf	hkbinary.emf	hkbison.emf	\
	hkblist.emf	hkbnf.emf	\
	hkc.emf		hkcfml.emf	hkcfms.emf	hkcobol.emf	\
	hkcpp.emf	hkcs.emf	hkcss.emf	hkcygwin.emf	\
	hkc3.emf	hkd.emf		hkdart.emf	\
	hkdiff.emf	hkdirlst.emf	hkdirtre.emf	\
	hkdoc.emf	hkdot.emf	hkdovecot.emf	\
	hkehf.emf	hkemf.emf	hkerf.emf	hkerlang.emf	\
	hkeuphor.emf	\
	hkf.emf		hkfetchmail.emf	hkfvwm.emf	\
	hkgo.emf	hkgroovy.emf	\
	hkfusion.emf	hkhaxe.emf	hkhask.emf	hkhtml.emf	\
	hkidl.emf	hkimake.emf	hkinfo.emf	hkini.emf	\
	hkipipe.emf	hkiss.emf	\
	hkjava.emf	hkjs.emf	hkjson.emf	hkjsp.emf	\
	hkjst.emf	hkjulia.emf	hkkotlin.emf	\
	hklatex.emf	hklhtml.emf	hklisp.emf	hklists.emf	\
	hklua.emf	hkmdview.emf	\
	hkm4.emf	hkmake.emf	hkman.emf	hkmd.emf	\
	hkmereg.emf	hkmeta.emf	hkmhg.emf	hkmod2.emf	\
	hknim.emf	hknroff.emf	hkoctave.emf	\
	hkpascal.emf	hkperl.emf	hkpf.emf 	hkphp.emf	\
	hkphps.emf	hkplsql.emf	hkpostfix.emf	hkps1.emf	\
	hkpseudo.emf	hkpsf.emf	hkpuml.emf	hkpython.emf	\
	hkr.emf		hkrbin.emf	hkrd.emf	\
	hkruby.emf	hkrul.emf	hkrust.emf	hkscala.emf	\
	hksamba.emf	hkscheme.emf	hksgml.emf	hksh.emf	\
	hkslang.emf	hkspec.emf	hksql.emf	hkswift.emf	\
	hktcl.emf	hktcldoc.emf	hktexi.emf	hktlsosd.emf	\
	hktools.emf	hkts.emf	hktxt.emf	hktypst.emf	\
	hkvala.emf	hkvb.emf	hkverilg.emf	hkvhdl.emf	\
	hkvlang.emf	hkvrml.emf	hkwiki.emf	\
	hkxml.emf	hkyaml.emf	hkzig.emf	\
	hpux.emf	htmlcore.emf	htmltool.emf	htmlutil.emf	\
	info.emf	insdate.emf	irix.emf	itemlist.emf	\
	javatags.emf	jsonview.emf	jst2html.emf	jst2ltx.emf	\
	jst2rtf.emf	jst2text.emf	jstags.emf	jstutl.emf	\
	keyboard.emf	killlist.emf	\
	language.emf	langutl.emf	linux.emf	list.emf	\
	luatags.emf	\
	macos.emf	mahjongg.emf	mail.emf	mailmerg.emf	\
	majormod.emf	matchit.emf	matrix.emf	mdtools.emf	\
	mdview.emf	\
	me.emf		mecua.emf	meemacs.emf	melogo.emf	\
	memcua.emf	menano.emf	menedit.emf	mevim.emf	\
	mepinst.emf	meserver.emf	\
	meth.emf	metris.emf	misc.emf	mouse.emf	\
	mouseosd.emf	mouserec.emf	msshift.emf	msyswin.emf	\
	narrow.emf	newuser.emf	notes.emf	notesutl.emf	\
	ntags.emf	\
	openbsd.emf	openstep.emf	organiza.emf	organizd.emf	\
	organize.emf	organizi.emf	organizl.emf	organizm.emf	\
	organizt.emf	organizw.emf	osd.emf		osdcua.emf	\
	osdemacs.emf	osdmcua.emf	osdhelp.emf	osdmisc.emf	\
	osdnano.emf	osdnedit.emf	osf1.emf				\
	pagefile.emf	password.emf	patience.emf	perltags.emf	\
	phptags.emf	print.emf	printall.emf	printd.emf	\
	printepc.emf	printers.emf	printf.emf	printstp.emf	\
	pydoc.emf	rdoc.emf	\
	rect.emf	\
	scheme.emf	schemeaw.emf	schemeal.emf	schemead.emf	\
	schemeay.emf	schemeb.emf	schemebc.emf	schemech.emf	\
	schemecf.emf	schemecl.emf	schemecm.emf	schemecn.emf	\
	schemebh.emf	schemed.emf	\
	schemedp.emf	schemedr.emf	schemegb.emf	schemege.emf	\
	schemegg.emf	schemego.emf	schemej.emf	schemelm.emf	\
	schemel.emf	schemel2.emf	schemelj.emf	schememd.emf	\
	schememw.emf	schememx.emf	schemepd.emf	schemepl.emf	\
	schemes.emf	schemesf.emf	schemetb.emf	schemetw.emf	\
	schemesd.emf	schemesl.emf	schemetn.emf	\
	schemevi.emf	schemosd.emf	\
	search.emf	session.emf	sessnstp.emf	spell.emf	\
	spellaut.emf	spellutl.emf	ssaver.emf	sunos.emf	\
	svn.emf		\
	tcltags.emf	textags.emf	toolbar.emf	tooldef.emf	\
	toollist.emf	tools.emf	toolstd.emf	toolstp.emf	\
	triangle.emf	typing.emf	\
	unixterm.emf	userstp.emf	utils.emf	\
	vbtags.emf	vcs.emf		vm.emf		\
	watch.emf	windows.emf	word.emf	\
	xfind.emf	xmlutil.emf	xrdb.emf	\
	zaurus.emf	zfile.emf
# ETFS:sh =ls *.etf
ETFS=	ada.etf		adoc.etf	asm.etf		asn1.etf	\
	autoit.etf	awk.etf		bibtex.etf	bison.etf	\
	c.etf		cfml.etf	cobol.etf	cpp.etf		\
	cs.etf		c3.etf		d.etf		\
	dart.etf	doc.etf		dot.etf		\
	emf.etf		erlang.etf	euphor.etf	\
	f.etf		f90.etf		fusion.etf	haxe.etf	\
	hask.etf	\
	h.etf		hpp.etf		html.etf	go.etf	\
	idl.etf		imake.etf	\
	java.etf	js.etf		jst.etf		julia.etf	\
	groovy.etf	kotlin.etf	latex.etf	lua.etf		\
	makefile.etf	md.etf		mhg.etf		mod2.etf	\
	newcomp.etf	newuser.etf	nim.etf		\
	nroff.etf	octave.etf	\
	pascal.etf	perl.etf	php.etf		plsql.etf	\
	ps1.etf		psf.etf		puml.etf	python.etf	\
	qd.etf		\
	rd.etf		rmd.etf		ruby.etf	rul.etf		\
	rust.etf	\
	scala.etf	sh.etf		spec.etf	sql.etf		\
	swift.etf	\
	tcl.etf		tcldoc.etf	ts.etf		typst.etf	\
	vala.etf	vlang.etf	vhdl.etf	\
	xml.etf		\
	zig.etf
#EAFS:sh=ls *.eaf
EAFS=	ada.eaf		adoc.eaf	asp.eaf		autoit.eaf	\
	awk.eaf		\
	c.eaf		c3.eaf		cfml.eaf	cpp.eaf		\
	cs.eaf		d.eaf		\
	dart.eaf	dot.eaf		emf.eaf		\
	erlang.eaf	euphor.eaf	\
	f.eaf		fusion.eaf	go.eaf		groovy.eaf	\
	haxe.eaf	hask.eaf	hkasp.eaf	hkc.eaf		\
	hkcpp.eaf	\
	hkemf.eaf	hkhtml.eaf	hkjsp.eaf	hkjst.eaf	\
	hknroff.eaf	hkphp.eaf	html.eaf	\
	java.eaf	js.eaf		jsp.eaf		jst.eaf		\
	julia.eaf	kotlin.eaf	latex.eaf	lua.eaf		\
	md.eaf		nim.eaf		octave.eaf	\
	pascal.eaf	perl.eaf	php.eaf		plsql.eaf	\
	ps1.eaf		puml.eaf	python.eaf	\
	r.eaf		rd.eaf		rust.eaf	scala.eaf	\
	sh.eaf		sgml.eaf	swift.eaf	\
	tcl.eaf		tcldoc.eaf	ts.eaf		txt.eaf		\
	typst.eaf	\
	vala.eaf	vlang.eaf	vhdl.eaf	zig.eaf
# ERFS:sh=ls *.erf
ERFS=	jstprint.erf	newuser.erf	\
	print.erf	printeps.erf	printhpl.erf	printwdw.erf	\
	printd.erf	printhpd.erf	printhtm.erf
# ERFS:sh=ls *.edf
EDFS=	matchit.edf	password.lst

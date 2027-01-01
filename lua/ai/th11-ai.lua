--古明地觉
--[想起]
function SmartAI:xiangqiDamageEffect(to)
	local fakeDamage=sgs.DamageStruct()
	fakeDamage.card=nil
	fakeDamage.nature= sgs.DamageStruct_Normal
	fakeDamage.damage=1
	fakeDamage.from=self.player
	fakeDamage.to= to
	local damage_effect = self:touhouNeedAvoidAttack(fakeDamage, self.player, to)
	if  to:objectName() == self.player:objectName() then
		damage_effect = false
	end
	return damage_effect
end
sgs.ai_skill_invoke.xiangqi = function(self,data)
	local from=self.player:getTag("xiangqi_from"):toPlayer()
	local to =self.player:getTag("xiangqi_to"):toPlayer()
	local damCard=self.player:getTag("xiangqi_card"):toCard()
	if not from or not to then return false end
	if not damCard then return false end

	local damage_effect = self:xiangqiDamageEffect(to)

	if not damage_effect then
		if self:isEnemy(from) and self:isFriend(to)  then
			return true
		elseif self:isFriend(from) and self:isFriend(to) and self:getOverflow(from) >3 then
			return true
		end
	end
	if self:isFriend(from)  and not self:isEnemy(to)  then
		return false
	elseif not self:isEnemy(from) and self:isFriend(to)  then
		return false
	end

	if damage_effect  then
		local needCausedamage = false
		if  self:isEnemy(to) then
			needCausedamage = true
		end

		local knownBasicNum = getKnownCard(from, self.player, "BasicCard", false, "hs")
		local knownTrickNum = getKnownCard(from, self.player, "TrickCard", false, "hs")
		local knownEquipNum = getKnownCard(from, self.player, "EquipCard", false, "hs")
		local UnknownNum = from:getHandcardNum() - knownBasicNum - knownTrickNum - knownEquipNum
		local knownSameNum = 0
		local knownDiffNum = 0
		if damCard:isKindOf("BasicCard") then
			knownSameNum  = knownBasicNum
			knownDiffNum  = knownTrickNum + knownEquipNum
		else
			knownSameNum  = knownTrickNum
			knownSameNum  = knownBasicNum + knownEquipNum
		end

		if self.player:hasSkills("duxin|duxin_hegemony")  then
			if needCausedamage and knownSameNum >0 then
				return true
			elseif not needCausedamage and knownDiffNum >0 then
				return true
			end
		end
		if damCard:isKindOf("BasicCard") then
			if self:isEnemy(to) then
				return true
			end
			if self:isFriend(to) then
				return  from:getHandcardNum()>=4
			end
		end
		if damCard:isKindOf("TrickCard") then
			if self:isFriend(to) then
				return true
			end
		end
	end
	return false
end
sgs.ai_skill_cardchosen.xiangqi = function(self, who, flags)
	local from=self.player:getTag("xiangqi_from"):toPlayer()
	local to =self.player:getTag("xiangqi_to"):toPlayer()

	local damCard=self.player:getTag("xiangqi_card"):toCard()

	local damage_effect = self:xiangqiDamageEffect(to)

	local cards = from:getHandcards()
	cards = sgs.QList2Table(cards)

	if self.player:hasSkills("duxin|duxin_hegemony") then
		if not damage_effect then
			local needReverse = not self:isFriend(from)
			self:sortByKeepValue(cards, needReverse)
			return cards[1]
		end

		local same =false
		if  self:isEnemy(to)  then
			same=true
		end

		self:sortByUseValue(cards, same)
		local keyword
		if  damCard:isKindOf("BasicCard") then
			keyword="BasicCard"
		else
			keyword="TrickCard"
		end
		for _,c in pairs (cards)do
			if same then
				if c:isKindOf(keyword) then
					return c
				end
			else
				if not c:isKindOf(keyword) then
					return c
				end
			end
		end
		return cards[1]
	end

	local j = math.random(1, #cards)
	return cards[j]
end
sgs.ai_slash_prohibit.xiangqi = function(self, from, to, card)
	if self:isFriend(from,to) then  return false end

	local can_kill = false
	local fakeDamage=sgs.DamageStruct()
	fakeDamage.card=card
	fakeDamage.nature= self:touhouDamageNature(card,from,to)
	fakeDamage.damage=1
	fakeDamage.from=from
	fakeDamage.to=to
	local final_damage=self:touhouDamage(fakeDamage,from, to)
	if final_damage.damage >= to:getHp() then
		can_kill = true
	end

	if not can_kill then
		local peach_num = 0
		for _,c in sgs.qlist(from:getCards("hs")) do
			if c:isKindOf("Peach") or c:isKindOf("Analeptic") then
				peach_num = peach_num + 1
			end
		end
		if peach_num >0 then
			if to:hasSkill("duxin") or to:hasShownSkill("duxin_hegemony") then
				return true
			else
				return peach_num >= ( from:getHandcardNum() /2)
			end
		end
	end
	return false
end
sgs.ai_cardneed.xiangqi = function(to, card, self)
	if not self:willSkipPlayPhase(to) then
		return  (not to:getWeapon() and  getCardsNum("Weapon",to,self.player)<1 and card:isKindOf("Weapon"))
		or (not to:getOffensiveHorse() and  getCardsNum("OffensiveHorse",to,self.player)<1 and card:isKindOf("OffensiveHorse"))
	end
end
--[读心 国]
sgs.ai_skill_invoke.duxin_hegemony = true

--古明地恋
--[埋火]
local maihuo_skill = {}
maihuo_skill.name = "maihuo"
table.insert(sgs.ai_skills, maihuo_skill)
function maihuo_skill.getTurnUseCard(self)
	if self.player:hasUsed("MaihuoCard") then return nil end
	local handcards = sgs.QList2Table(self.player:getHandcards())
	if #handcards==0 then return nil end
	self:sortByUseValue(handcards)
	local reds={}
	for _,c in pairs (handcards) do
		if c:isRed() then
			table.insert(reds,c)
		end
	end
	if #reds>0 then
		return sgs.Card_Parse("@MaihuoCard=" .. reds[1]:getEffectiveId())
	else
		return sgs.Card_Parse("@MaihuoCard=" .. handcards[1]:getEffectiveId())
	end
end
sgs.ai_skill_use_func.MaihuoCard = function(card, use, self)
		local target = self:touhouFindPlayerToDraw(false, 2)
		if not target and #self.friends_noself>0 then
			target= self.friends_noself[1]
		end
		if target then
			use.card = card
			if use.to then
				use.to:append(target)
				if use.to:length() >= 1 then return end
			end
		end
end
sgs.maihuo_suit_value = {
	heart=3.9,
	diamond = 3.9
}
sgs.ai_use_value.MaihuoCard = 7
sgs.ai_use_priority.MaihuoCard = 7
sgs.ai_card_intention.MaihuoCard = -70

sgs.ai_skill_property.maihuo = { effect = {{"DrawEffect"},{"DrawEffect"}},
--effect1 means that target draw, effect2 means that maihuo skillonwer draw
	trigger =       {{"NotActive"}, {"Unknown"}},
	target =        {{"OtherAlivePlayers"}, {"SkillOwner"}},
}

--麻痹，filter event 居然是比gamerule还慢的
--[[function SmartAI:maihuoIntention(player)
    if player:hasSkill("maihuo", false, false) and not player:hasUsed("MaihuoCard") and not player:hasFlag("PlayPhaseTerminated") then
		local lord=self.room:getLord()
		if lord  then
			local overflow  =self:getOverflow(player)>0
			if overflow then
				sgs.updateIntention(player, lord, 30)
			end
		end
	end
end]]

--[无念]
function wunian_judge(self,user,card)
	if not card then return 0 end
	if card:isKindOf("AmazingGrace") then
		return 2
	end
	if card:isKindOf("GodSalvation") then
		return 2
	end
	if card:isKindOf("AwaitExhausted") or card:isKindOf("AwaitExhaustedHegemony") or card:isKindOf("ExNihilo") or card:isKindOf("AllianceFeast") then
		return 2
	end
	if card:isKindOf("IronChain") then
		if self.player:isChained() then
			return 2
		else
			return 1
		end
	end
	if   card:isKindOf("Dismantlement") or card:isKindOf("Snatch") then
		if self:isFriend(user) and self.player:getCards("j"):length()>0 then
			return 2
		end
		if self:isEnemy(user) and self.player:getCards("j"):length()>0  and target:isNude() then
			return 2
		end
		return 1
	end
	return 1
end
sgs.ai_skill_invoke.wunian_hegemony =function(self,data)
	local user = self.room:getTag("wunian_hegemony_use"):toCardUse().from
	local card=self.room:getTag("wunian_hegemony_use"):toCardUse().card
	if not user then  return false end
	local res=wunian_judge(self,user,card)
	if res==1 then--杀等危害性牌
		return true
	end
	--if res==2  then --有益牌
	--end
	return false
end

function SmartAI:getDamageSource(attacker)
	if not attacker or attacker:hasSkill("wunian")  then
		return false
	end
	return true
end

--灵乌路空
--[耀斑]
sgs.ai_skill_use["@@yaoban"] = function(self, prompt)
	if self.player:isKongcheng() then return "." end

	local targets={}
	for _, p in sgs.qlist(self.room:getOtherPlayers(self.player)) do
		if p:hasFlag("Global_yaobanFailed") and self:isEnemy(p) then
			local fakeDamage=sgs.DamageStruct()
			fakeDamage.card=nil
			fakeDamage.nature= sgs.DamageStruct_Normal
			fakeDamage.damage=1
			fakeDamage.from=self.player
			fakeDamage.to=p
			local yaoban_effect = self:touhouNeedAvoidAttack(fakeDamage, self.player, p)
			if   yaoban_effect then
				table.insert(targets,p)
			end
		end
	end

	if #targets ==0 then return "."  end
	self:sort(targets,"hp")
	local cards = self.player:getHandcards()
	cards = sgs.QList2Table(cards)
	self:sortByKeepValue(cards)
	--return "#yaoban:" ..cards[1]:getEffectiveId().. ":->" .. targets[1]:objectName()
	return "@YaobanCard=" ..cards[1]:getEffectiveId().. "->" .. targets[1]:objectName()
end
sgs.ai_card_intention.YaobanCard = 60
sgs.ai_slash_prohibit.yaoban = function(self, from, to, card)
	local fakeDamage=sgs.DamageStruct()
	fakeDamage.card=nil
	fakeDamage.nature= sgs.DamageStruct_Normal
	fakeDamage.damage=1
	fakeDamage.from=to

	if self:isEnemy(from,to) then
		if to:hasSkill("yaoban") and to:hasSkill("here") and not self:isWeak(to) and not to:isKongcheng() then
			for _,friend in ipairs(self:getFriends(from)) do
				fakeDamage.to=friend
				if friend:getHp()<2 and self:touhouDamageInflicted(fakeDamage,to,friend).damage>0 then
					return true
				end
			end
		end
	end
	return false
end

function SmartAI:copyHereSlash(card)
	if not card:isKindOf("Slash") then
		return card
	end
	if card:isKindOf("FireSlash")then
		return card
	end
	local new_slash = sgs.cloneCard("fire_slash",card:getSuit(), card:getNumber())
	if (card:getSubcards():length()>0) then
		new_slash:addSubcards(card:getSubcards())
	else
		local id = card:getEffectiveId()
		if (id>-1) then
			new_slash:addSubcard(id)
		end
	end
	if (card:getSkillName()) then
		new_slash:setSkillName(card:getSkillName())
	end
	for _,flag in pairs(card:getFlags()) do
		new_slash:setFlags(flag)
	end
	return new_slash
end
--[核热]
sgs.ai_skill_invoke.here =  true

--火焰猫燐
--[怨灵]
sgs.ai_skill_invoke.yuanling = function(self,data)
	local target=self.player:getTag("yuanling"):toPlayer()
	if self:isEnemy(target) then
		return true
	end
end

--[送葬]

local songzang_getCardsNum = false

function Cansave(self,dying,need_peachs)
	local all =self.room:getAlivePlayers()
	local peach_asked=true
	self.room:sortByActionOrder(all)
	local peachs=0
	for _,p in sgs.qlist(all) do
		if peach_asked and p:objectName() ==self.player:objectName() then
			peach_asked=false
		end
		if not peach_asked then
			if self:isFriend(p,dying) then
				-- we should guarantee that songzang_getCardsNum is cleared even if getCardsNum errored out
				-- so we use pcall here
				songzang_getCardsNum = true
				local ok, n = pcall(getCardsNum, "Peach", p, self.player)
				songzang_getCardsNum = false
				if not ok then n = 0 end
				peachs=peachs+ n
				if p:objectName() ==dying:objectName() then
					peachs=peachs+ getCardsNum("Analeptic", p, self.player)
				end
			end
		end
	end

	return peachs +1 >= need_peachs
end

sgs.songzang_suit_value = {
	spade = 4.9
}
sgs.ai_cardneed.songzang = function(to, card, self)
	return  card:getSuit()==sgs.Card_Spade
end

function sgs.ai_cardsview_valuable.songzang(self, class_name, player)
	if songzang_getCardsNum then return nil end
	if class_name ~= "Peach" then return nil end
	local dying =self.player:getTag("songzang_dying"):toDying()
	local source = self:findRealKiller(dying.who, dying.damage)
	local executor = self:executorRewardOrPunish(dying.who, dying.damage)
	local target=self.room:getCurrentDyingPlayer()
	if not target then return nil end
	local cards ={}
	for _,card in sgs.qlist(self.player:getCards("hes")) do
		if card:getSuit()==sgs.Card_Spade then
			table.insert(cards,card)
		end
	end
	if #cards==0 then return nil end
	self:sortByKeepValue(cards)

	local need_kill=false

	if self.player:getRoom():getMode():find("hegemony") then
		need_kill = self:isEnemy(target)
	else
		local self_role = self.player:getRole()

		local target_role=sgs.ai_role[target:objectName()]

		local need_peachs = math.abs(target:dyingThreshold()-target:getHp())
		if self_role== "loyalist" or self_role =="lord" then
			if self:isEnemy(target)  then
				if self:getOverflow()>0 then
					need_kill=true
				else
					local can_save= Cansave(self,target,need_peachs)
					if can_save then
						need_kill=true
					elseif target_role=="rebel"  then
						if source and  self:isFriend(source) then
						else
							need_kill=true
						end
					end
				end
			end
		end
		if self_role== "renegade" then
			local can_save=Cansave(self,target,need_peachs)
			if self:isEnemy(target) then
				if self:getOverflow()>0 and not (target:isLord() and self.room:alivePlayerCount()>2) then
					need_kill=true
				end
				if can_save then
					need_kill=true
				elseif target_role=="rebel" then
					if source and source:hasLordSkill("tymhwuyu") then
					else
						need_kill=true
					end
				end
			else
				if can_save then
				elseif target_role=="rebel" then
					if source and source:hasLordSkill("tymhwuyu") then
					else
						need_kill=true
					end
				end
			end
		end
		if self_role== "rebel" then
			if self:isFriend(target)
			and source and not self:isFriend(source)
			and not source:hasLordSkill("tymhwuyu") then
				songzang_getCardsNum = true
				local ok, card_str = pcall(self.willUsePeachTo, self, target)
				songzang_getCardsNum = false
				if not ok then card_str = "." end
				if card_str =="." then
					need_kill=true
				end
			end
			if self:isEnemy(target) then
				if self:getOverflow()>0 then
					need_kill=true
				elseif target:isLord() then
					need_kill=true
				else
					need_kill = Cansave(self,target,need_peachs)
				end
			end
		end

	end

	if not need_kill  then return nil end
	return "@SongzangCard="..cards[1]:getId()
end

--星熊勇仪
--[怪力]
function SmartAI:canGuaili(slash)
	if not self.player:hasSkill("guaili") then return false end
	for _,c in sgs.qlist(self.player:getCards("hs")) do
		if c:getEffectiveId() ~= slash:getEffectiveId() and c:isRed() then
			return true
		end
	end
	return false
end
sgs.ai_skill_cardask["@guaili"] = function(self, data)
	local effect = data:toSlashEffect()
	if self:isEnemy(effect.to) then
		local redCards = {}
		for _,c in sgs.qlist(self.player:getCards("hs")) do
			if  c:isRed() then
				table.insert(redCards, c)
			end
		end
		if #redCards == 0 then return "." end

		self:sortByKeepValue(redCards)
		local need_discard = false
		if self:getOverflow(self.player) <=1 and redCards[#redCards]:isKindOf("Peach") then
			if self:hasHeavySlashDamage(effect.from, effect.slash, effect.to) then
				need_discard = true
			elseif getCardsNum("Jink", effect.to, self.player) < 1 or sgs.card_lack[effect.to:objectName()]["Jink"] >0 then
				need_discard = true
			elseif self:isWeak(effect.to) then
				need_discard = true
			end
		else
			need_discard= true
		end
		if need_discard then
			return "$" .. redCards[#redCards]:getId()
		end
	end
	return "."
end
sgs.guaili_suit_value = {
	heart = 3.9,
	diamond = 3.9
}
sgs.guaili_keep_value = {
	Slash = 7
}
sgs.ai_cardneed.guaili = function(to, card, self)
	if not self:willSkipPlayPhase(to) then
		return card:isKindOf("Slash") or card:isRed()
	end
end

--[酒豪]
local jiuhao_skill = {}
jiuhao_skill.name = "jiuhao"
table.insert(sgs.ai_skills, jiuhao_skill)
jiuhao_skill.getTurnUseCard = function(self, inclusive)
	if not self.player:hasFlag("jiuhao") or self.player:hasFlag("jiuhaoused") then return nil end
	return sgs.Card_Parse("@JiuhaoCard=.")
end
sgs.ai_skill_use_func.JiuhaoCard=function(card,use,self)
	local card = sgs.cloneCard("slash", sgs.Card_NoSuit, 0)
	card:setSkillName("jiuhao")
	card:setFlags("jiuhao")
	local dummy_use = { isDummy = true, to = sgs.SPlayerList() }
	self:useBasicCard(card, dummy_use)

	if not dummy_use.card then return end

	if dummy_use.to and not dummy_use.to:isEmpty() then
		slash_targets = 1 + sgs.Sanguosha:correctCardTarget(sgs.TargetModSkill_ExtraTarget, self.player, card)
		for _, p in sgs.qlist(dummy_use.to) do
			use.card = card
			if use.to then use.to:append(p) end
			if not use.to or self.slash_targets <= use.to:length() then return end
		end
	end
end
sgs.ai_cardneed.jiuhao = function(to, card, self)
	return  card:isKindOf("Analeptic") or card:isKindOf("Peach")
end
sgs.ai_use_priority.JiuhaoCard = sgs.ai_use_priority.Slash

--水桥帕露西
--[嫉妒]
sgs.ai_skill_cardask["@jidu"] = function(self, data)
	local use = data:toCardUse()
	if self:touhouCardUseEffectNullify(use, self.player) then return "." end
	local e = 0
	local f = 0
	--需要预估伤害值
	for _,p in sgs.qlist(use.to) do
		if self:isFriend(p) then
			f = f+1
		end
		if self:isEnemy(p) then
			e = e+1
		end
	end
	if e <= f then return "." end

	local cards = sgs.QList2Table(self.player:getCards("hes"))
	self:sortByUseValue(cards, true)
	if #cards <= 0 then return "." end
	return "$" .. cards[1]:getId()
end
--[葛笼]
sgs.ai_skill_invoke.gelong = function(self,data)
	--local damage = data:toDamage()
	--return not self:isFriend(damage.from)
	local target = data:toPlayer()
	return (not self:isFriend(target))  and target:faceUp()
end
sgs.ai_skill_choice.gelong= function(self)
	if not self.player:faceUp() or self.player:isWounded() then
		return "gelong2"
	end
	return "gelong1"
end

--黑谷山女
--[传染]
sgs.ai_skill_invoke.chuanran =  true
sgs.ai_skill_invoke.chuanran_hegemony  =function(self,data)
	local player = data:toPlayer()
	return not self:isFriend(player)
end
sgs.ai_skill_playerchosen.chuanran = function(self, targets)
	local otherTargets = {}
	local enemyTargets = {}
	for _,p in sgs.qlist(targets) do
		if (self:isEnemy(p)) then
			table.insert(enemyTargets, p)
		else
			table.insert(otherTargets, p)
		end
	end
	if #enemyTargets > 0 then
		self:sort(enemyTargets, "defenseSlash")
		--暂时不考虑什么  SmartAI:slashProhibit(card, enemy, from)
		--和damageEffect
		return enemyTargets[1]
	end

	return otherTargets[1]
end

--[热病]
sgs.ai_skill_playerchosen.rebing = function(self, targets)
	local current = self.room:getCurrent()
	local hasSlash  = getCardsNum("Slash", current, self.player) > 0
	if (self:isFriend(current) and not hasSlash) then return nil end
	local otherTargets = {}
	local enemyTargets = {}
	for _,p in sgs.qlist(targets) do
		if (self:isEnemy(p)) then
			table.insert(enemyTargets, p)
		else
			table.insert(otherTargets, p)
		end
	end
	if #enemyTargets > 0 then
		self:sort(enemyTargets, "defenseSlash")
		--暂时不考虑什么  SmartAI:slashProhibit(card, enemy, from)
		--和damageEffect
		return enemyTargets[1]
	end
	if #otherTargets > 0 and self:isEnemy(current) then
		self:sort(enemyTargets, "defenseSlash")
		target = otherTargets[#otherTargets]
		--没有具体的slash 无法考证slashEffective
		if not hasSlash then
			return target
		elseif not self:isWeak(target) and current:getHandcardNum() <=2 then
			return target
		end
	end
	return nil
end

--琪斯美
sgs.ai_skill_use["@@liaoluo"] = function(self)
	local viewAsSlash = sgs.Sanguosha:cloneCard("FireSlash", sgs.Card_SuitToBeDecided, -1)
	viewAsSlash:setSkillName("liaoluo")
	viewAsSlash:setShowSkill("liaoluo")
	local use = {isDummy = true, to = sgs.SPlayerList()}
	self:useCardFireSlash(viewAsSlash, use)
	viewAsSlash:deleteLater()
	if use.card then
		-- 杀！
		local realUse = sgs.CardUseStruct()
		realUse.card = viewAsSlash
		realUse.to = use.to
		return realUse:toString()
	end
end
sgs.ai_skill_invoke.youju = function(self)
	local use = self.player:getTag("youju"):toCardUse()
	local bad = {
		"Duel",
		"Snatch",
		"Dismantlement",
		"IronChain",
		"BoneHealing",
		"SavageAssault",
		"ArcheryAttack",
		"FireAttack",
		"Collateral",
		"Indulgence",
		"SupplyShortage",
	}
	local good = {
		"SavageAssault",
		"ArcheryAttack",
	}
	if use.from and use.card then
		if self:isEnemy(use.from) then
			for _, b in ipairs(bad) do
				if use.card:isKindOf(b) then return true end
			end
		end
		if self:isFriend(use.from) and (not self:isWeak(self.player)) and (not self.player:isKongcheng()) then
			for _, g in ipairs(good) do
				if use.card:isKindOf(g) then return true end
			end
		end
	end
end

-- 以下为国战技能AI
sgs.ai_skill_invoke.tongju_hegemony  = true
--[钓瓶]
sgs.ai_skill_invoke.diaoping_hegemony  =function(self,data)
	if self.player:isKongcheng() then return false end
    return true
end

--地灵殿SP萃香
--[萃集]
sgs.ai_skill_choice.cuiji=function(self, choices, data)
	local s = choices:split("+")
	return s[#s]
end
sgs.ai_skill_choice.cuiji_suit =function(self)
	if self:isWeak(self.player) then
		return "red"
	else
		return "black"
	end

end
--[萃集 国]
sgs.ai_skill_invoke.cuiji_hegemony = true
sgs.ai_skill_choice.cuiji_hegemony_suit = function(self, choices, data)
	local cards = self.player:getCards("hes")
	local slash = false
	local nonbasic = false
	for _, c in sgs.qlist(cards) do
		if c:isKindOf("Slash") then
			slash = true
		elseif c:getTypeId() ~= sgs.Card_TypeBasic and not c:isKindOf("Nullification") then
			nonbasic = true
		end
		if slash and nonbasic then
			break
		end
	end

	if slash or not nonbasic then
		return "nonbasic"
	end
	return "basic"
end

--[百鬼]
local baigui_skill = {}
baigui_skill.name = "baigui"
table.insert(sgs.ai_skills, baigui_skill)
baigui_skill.getTurnUseCard = function(self, inclusive)
		local cards = self.player:getCards("hs")

		cards=self:touhouAppendExpandPileToList(self.player,cards)
		cards = sgs.QList2Table(cards)
		self:sortByUseValue(cards, true)

		local can_use=false
		local weak_targets1=0
		local weak_targets2=0
		targets1=self:getEnemies(self.player)
		targets2=self:getFriends(self.player)
		if #targets1 >= #targets2+1 then
			can_use=true
		end
		for _,target in pairs(targets1) do
			if self:isWeak(target) then
				weak_targets1=weak_targets1+1
			end
		end
		for _,target in pairs(targets2) do
			if self:isWeak(target) then
				weak_targets2=weak_targets2+1
			end
		end
		if weak_targets1>weak_targets2 then
			can_use=true
		end

		if not can_use then return false end
		local spade_card
		for _, card in ipairs(cards) do
				if  card:getSuit()==sgs.Card_Spade and  not isCard("Peach", card, self.player) and not isCard("ExNihilo", card, self.player) then
						spade_card = card
						break
				end
		end
		if spade_card then
				local suit = spade_card:getSuitString()
				local number = spade_card:getNumberString()
				local card_id = spade_card:getEffectiveId()
				local trick_str = ("savage_assault:baigui[%s:%s]=%d"):format(suit, number, card_id)
				local trick = sgs.Card_Parse(trick_str)

				assert(trick)
				return trick
		end
end
sgs.baigui_suit_value = {
	spade = 3.9
}
sgs.ai_use_value.baigui = sgs.ai_use_value.SavageAssault
sgs.ai_use_priority.baigui = sgs.ai_use_priority.SavageAssault
sgs.ai_cardneed.baigui = function(to, card, self)
	return  card:getSuit()==sgs.Card_Spade
end
--[酒虫]
sgs.ai_view_as.jiuchong = function(card, player, card_place)
	local suit = card:getSuitString()
	local number = card:getNumberString()
	local card_id = card:getEffectiveId()
	if card:getSuit()==sgs.Card_Heart and card_place == sgs.Player_PlaceHand then
		return ("analeptic:jiuchong[%s:%s]=%d"):format(suit, number, card_id)
	end
end

local jiuchong_skill = {}
jiuchong_skill.name = "jiuchong"
table.insert(sgs.ai_skills, jiuchong_skill)
jiuchong_skill.getTurnUseCard = function(self, inclusive)
		local cards = self.player:getCards("hs")
		cards=self:touhouAppendExpandPileToList(self.player,cards)
		cards = sgs.QList2Table(cards)
		self:sortByUseValue(cards, true)

		local heart_card
		for _, card in ipairs(cards) do
				if  card:getSuit()==sgs.Card_Heart and  not isCard("Peach", card, self.player) and not isCard("ExNihilo", card, self.player)
					   and (self:getUseValue(card) < sgs.ai_use_value.Analeptic or inclusive or sgs.Sanguosha:correctCardTarget(sgs.TargetModSkill_Residue, self.player, sgs.cloneCard("slash")) > 0) then
						heart_card = card
						break
				end
		end
		if heart_card then
				local suit = heart_card:getSuitString()
				local number = heart_card:getNumberString()
				local card_id = heart_card:getEffectiveId()
				local analeptic_str = ("analeptic:jiuchong[%s:%s]=%d"):format(suit, number, card_id)
				local analeptic = sgs.Card_Parse(analeptic_str)

				assert(analeptic)
				return analeptic
		end
end
sgs.jiuchong_suit_value = {
	heart = 3.9
}
sgs.ai_cardneed.jiuchong = function(to, card, self)
	return  card:getSuit()==sgs.Card_Heart
end

--神崎(古明地觉/烛事)
--[烛事] 主公技: 你的出牌阶段弃牌阶段弃牌时，可令同阵营武将(3技能之一)中获得你弃牌的角色使用此牌或获得之
-- 流程: askForPlayerChosen(觉, 同盟 "dld" 武将, "zhushi", "@zhushi-select") → 该武将 askForAG(ids, "zhushi")
--      → 以本阶段弃置的一张牌当技能牌使用("@@ZhushiOtherVS")或直接获得

-- 意图: 传染/热病 选敌人偏敌意、选其他偏友好; 嘱事(给牌)偏友好
sgs.ai_playerchosen_intention.chuanran = function(self, from, to)
	sgs.updateIntention(from, to, self:isEnemy(to) and 30 or -20)
end
sgs.ai_playerchosen_intention.rebing = function(self, from, to)
	sgs.updateIntention(from, to, self:isEnemy(to) and 30 or -20)
end
sgs.ai_playerchosen_intention.zhushi = function(self, from, to)
	sgs.updateIntention(from, to, self:isEnemy(to) and 30 or -20)
end
sgs.ai_skill_playerchosen.zhushi = function(self, targets)
	-- 让手牌最少/最需要牌的同阵营武将拿牌
	local list = sgs.QList2Table(targets)
	if #list == 0 then return nil end
	local best
	for _, p in ipairs(list) do
		if self:isFriend(p) then
			if not best or p:getHandcardNum() < best:getHandcardNum() then best = p end
		end
	end
	return best or list[1]
end
sgs.ai_skill_askforag.zhushi = function(self, card_ids)
	-- 弃牌堆里的牌：优先自己用着最顺手; 否则拿最值钱的一张
	if #card_ids == 0 then return nil end
	local cards = {}
	for _, id in ipairs(card_ids) do
		local c = sgs.Sanguosha:getCard(id)
		if c then table.insert(cards, c) end
	end
	if #cards == 0 then return nil end
	self:sortByUseValue(cards, true)
	return cards[1]:getEffectiveId()
end
sgs.ai_skill_use["@@ZhushiOtherVS"] = function(self, prompt)
	-- 目标角色刚被给一张牌(property zhushi_cardid)，问是否使用它
	local id_str = self.player:property("zhushi_cardid"):toString()
	if id_str == "" then return "." end
	local card = sgs.Sanguosha:getCard(tonumber(id_str))
	if not card then return "." end
	local dummy_use = { isDummy = true, to = sgs.SPlayerList() }
	if card:isKindOf("Slash") then
		self:useSlash(card, dummy_use)
	elseif card:isKindOf("EquipCard") then
		self:useEquipCard(card, dummy_use)
	elseif card:getTypeId() == sgs.Card_TypeTrick then
		self:useTrickCard(card, dummy_use)
	else
		self:useBasicCard(card, dummy_use)
	end
	if dummy_use.card then return dummy_use.card:toString() end
	return "."
end

--[埋火] 发动者选择: 摸两张 还是 回复1点体力
sgs.ai_skill_choice.maihuo = function(self, choices, data)
	-- 受伤且血线紧张时回复；否则摸牌
	if self.player:isWounded() and (self:isWeak(self.player) or self.player:getLostHp() >= 2) then
		return "recover"
	end
	return "draw"
end

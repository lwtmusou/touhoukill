--八坂神奈子
--[神德]
sgs.ai_skill_invoke.shende = true
sgs.ai_skill_discard.shende = function(self)
	local to_discard = {}
	local cards = self.player:getHandcards()
	cards = sgs.QList2Table(cards)
	self:sortByKeepValue(cards)

	table.insert(to_discard, cards[1]:getEffectiveId())

	return to_discard
end

local shende_skill = {}
shende_skill.name = "shende"
table.insert(sgs.ai_skills, shende_skill)
function shende_skill.getTurnUseCard(self)
	if self.player:getPile("shende"):length() < 2 then return nil end
	if self:hasWeiya() then return nil end
	local ids=self.player:getPile("shende")
	ids = sgs.QList2Table(ids)
	return sgs.Card_Parse("slash:shende[to_be_decided:-1]=" .. tostring(ids[1]) ..  "+" .. tostring(ids[2]))
end
sgs.ai_cardsview_valuable.shende = function(self,classname,player)
	if self:hasWeiya() then return nil end
	local objectNames = {
		Peach = "peach",
		Slash = "slash",
	}
	if objectNames[classname] then
		local ids=player:getPile("shende")
		if ids:length()<2 then return end
		ids = sgs.QList2Table(ids)
		return objectNames[classname] .. ":shende[to_be_decided:-1]=" .. tostring(ids[1]) ..  "+" .. tostring(ids[2])
	end
end
sgs.ai_view_as.shende = function(card, player, card_place)
	local ids=player:getPile("shende")
	if ids:length()<2 then return end
	ids = sgs.QList2Table(ids)
	return "slash:shende[to_be_decided:-1]=" .. tostring(ids[1]) ..  "+" .. tostring(ids[2])
end
sgs.ai_cardneed.shende = function(to, card, self)
	return  card:isKindOf("Slash")
end
sgs.shende_keep_value = {
	Slash           = 5.7
}

--[供奉]
local gongfengvs_skill = {}
gongfengvs_skill.name = "gongfeng_attach"
table.insert(sgs.ai_skills, gongfengvs_skill)
function gongfengvs_skill.getTurnUseCard(self)
	if self.player:isKongcheng() then return nil end
	if self.player:getKingdom() ~="fsl" then return nil end
	local handcards = {}
	for _,c in sgs.qlist(self.player:getCards("hs")) do
		if c:isKindOf("Slash") then
			table.insert(handcards, c)
		end
	end
	if #handcards  ==0 then return nil end
	self:sortByUseValue(handcards)

	return sgs.Card_Parse("@GongfengCard=" .. handcards[1]:getEffectiveId())
end
sgs.ai_skill_use_func.GongfengCard = function(card, use, self)
	local targets = {}
	for _,friend in ipairs(self.friends_noself) do
		if friend:hasSkill("gongfeng") then
			if not friend:hasFlag("gongfengInvoked") then
				table.insert(targets, friend)
			end
		end
	end
	if #targets > 0 then
		use.card = card
		if use.to then
			use.to:append(targets[1])
			return
		end
	end
end
sgs.ai_skill_invoke.gongfeng_attach = true
sgs.ai_card_intention.GongfengCard = -40

--洩矢诹访子
--[不输]
function findBushuCard(self,from)
	local selfPoint = self:getMaxCard():getNumber()
	local fromCard
	local fromPoint
	if self:isFriend(from) then
		fromCard = self:getMinCard(from)
	else
		fromCard = self:getMaxCard(from)
	end
		if not fromCard then
			fromPoint = 6
		else
			fromPoint = fromCard:getNumber()
		end
	if selfPoint > fromPoint then
		return self:getMaxCard()
	else
		return self:getMinCard()
	end
end
sgs.ai_skill_invoke.bushu =function(self,data)
	local damage=data:toDamage()
	local from=damage.from
	local to=damage.to
	if self:isFriend(from) then return false end
	local need_pindian
	if self:isFriend(to) then
		if self:isWeak(to) then
			if not self.player:isKongcheng() then
				need_pindian =true
			end
		else
			if self.player:getHandcardNum()>1 then
				need_pindian = true
			end
		end
	end
	if need_pindian then
		bushucard = findBushuCard(self,from)
		self.bushu_card= bushucard:getEffectiveId()
		return true
	end
	return false
end
function sgs.ai_skill_pindian.bushu(minusecard, self, requester, maxcard)
	if self:isFriend(requester) then
		return self:getMinCard()
	end
	return self:getMaxCard()
end
sgs.ai_choicemade_filter.skillInvoke.bushu = function(self, player, args, data)
	local damage = data:toDamage()
	local to =damage.to
	local from =damage.from
	if from and to and from:objectName()~= to:objectName() then
		if args[#args] == "yes" then
				sgs.updateIntention(player, to, -50)
		elseif not sgs.GetConfig("EnableHegemony", false) then
			if sgs.evaluatePlayerRole(to) ~= "neutral" then
				local num = player:getHandcardNum()
				--if  num >= 3 and not self:isFriend(from, to)  then  --不用夹带私有的判断身份信息的isFriend  isFriend只适合用于自己的出牌策略
				--update身份时，作为参考信息的身份信息 应该是公用列表的self.role的信息
				if num >= 3 and sgs.evaluatePlayerRole(from) ~= sgs.evaluatePlayerRole(to) then
					sgs.updateIntention(player, to, 20)
				end
			end
		end
	end
end

sgs.ai_cardneed.bushu = function(to, card, self)
	if not self:willSkipPlayPhase(to) then
		return  (not to:getWeapon() and  getCardsNum("Weapon",to,self.player)<1 and card:isKindOf("Weapon"))
		or (not to:getOffensiveHorse() and  getCardsNum("OffensiveHorse",to,self.player)<1 and card:isKindOf("OffensiveHorse"))
	end
end

--[传承]

-- 意图: 传承/传承(国战) 把牌/技能给友方 -> 偏友好(动态)
sgs.ai_playerchosen_intention.chuancheng = function(self, from, to)
	sgs.updateIntention(from, to, self:isEnemy(to) and 20 or -20)
end
sgs.ai_playerchosen_intention.chuancheng_hegmony = function(self, from, to)
	sgs.updateIntention(from, to, self:isEnemy(to) and 20 or -20)
end
sgs.ai_skill_playerchosen.chuancheng = function(self,targets)
	local target_table =sgs.QList2Table(targets)
	if #target_table==0 then return false end
	local chuancheng_target
	local lord
	if self.player:getRole() == "loyalist"  then
		lord=getLord(self.player)
	end
	if lord and not lord:hasSkill("chuancheng") then return lord end
	self:sort(target_table, "value",true)
	for _,target in pairs(target_table) do
		if  self:isFriend(target) then
			chuancheng_target=target
			break
		end
	end
	if chuancheng_target then
		return chuancheng_target
	end
	return nil
end
sgs.ai_skill_playerchosen.chuancheng_hegmony = function(self,targets)
	local target_table =sgs.QList2Table(targets)
	if #target_table==0 then return false end
	local chuancheng_target
	self:sort(target_table, "value",true)
	for _,target in pairs(target_table) do
		if  self:isFriend(target) then
			chuancheng_target=target
			break
		end
	end
	if chuancheng_target then
		return chuancheng_target
	end
	return nil
end

--东风谷早苗
--[祭仪]
sgs.ai_skill_cardask["@dfgzmjiyi-discard"] = function(self)
	local ids = {}

	local cards = sgs.QList2Table(self.player:getCards("hs"))
	if #cards > 0 then
		if self.player:isSkipped(sgs.Player_Play) then
			self:sortByKeepValue(cards)
		else
			self:sortByUseValue(cards)
		end
		table.insert(ids, cards[#cards]:getId())
	end
	if self.player:getArmor() and self.player:getArmor():isKindOf("SilverLion") and self.player:isWounded() then
		table.insert(ids, self.player:getArmor():getId())
	elseif #cards > 1 then
		table.insert(ids, cards[#cards - 1]:getId())
	end

	if #ids == 2 then
		local idstrings = {}
		for _, id in ipairs(ids) do
			table.insert(idstrings, tostring(id))
		end
		return "$" .. table.concat(idstrings, "+")
	end
end

--[奇迹]
local qiji_skill = {}
qiji_skill.name = "qiji"
table.insert(sgs.ai_skills, qiji_skill)
qiji_skill.getTurnUseCard = function(self)
	if self.player:getHandcardNum()~=1 or self.player:getMark("qiji")>0 then
		return nil
	end
	local card = self.player:getHandcards():first()
	if card:isKindOf("peach") then
		for _,p in pairs(self.friends) do
			if self:isWeak(p) then
				return nil
			end
		end
	end
	local choices={}

	local qiji = "peach|super_peach|savage_assault|archery_attack|ex_nihilo|god_salvation|dismantlement"
	local qijis = qiji:split("|")
	if self.room:getMode():find("hegemony") then
		table.removeOne(qijis, "super_peach")
	end
	for i = 1, #qijis do
		local forbidden = qijis[i]
		forbid = sgs.cloneCard(forbidden, card:getSuit(),card:getNumber())
		if self.player:isCardLimited(forbid, sgs.Card_MethodUse, true) or not forbid:isAvailable(self.player) then
		else
			table.insert(choices,qijis[i])
		end
	end
	local suit = card:getSuitString()
	local number = card:getNumberString()
	local card_id = card:getEffectiveId()

	local choice
	if  table.contains(choices,"super_peach") then
		choice = "super_peach"
	elseif table.contains(choices,"peach") then
		choice = "peach"
	end
	if not choice and table.contains(choices,"dismantlement") then
		for _,p in pairs(self.friends_noself) do
			if p:containsTrick("indulgence") or  p:containsTrick("supply_shortage")  then
				choice="dismantlement"
			end
		end
	end
	if not choice and table.contains(choices,"god_salvation") then
		local aoe = sgs.cloneCard("god_salvation",card:getSuit(), card:getNumber())
		if self:willUseGodSalvation(aoe) then
				choice="god_salvation"
		end
	end
	if not choice and table.contains(choices,"savage_assault") then
		local aoe = sgs.cloneCard("savage_assault",card:getSuit(), card:getNumber())
		if self:getAoeValue(aoe, self.player)>0 then
				choice="savage_assault"
		end
	end
	if not choice and table.contains(choices,"archery_attack") then
		local aoe = sgs.cloneCard("archery_attack",card:getSuit(), card:getNumber())
		if self:getAoeValue(aoe, self.player)>0 then
				choice="archery_attack"
		end
	end
	if not choice and table.contains(choices,"ex_nihilo")  then
		choice="ex_nihilo"
	end
	if not choice then
		return nil
	end
	local str= (choice..":qiji[%s:%s]=%d"):format(suit, number, card_id)

	local parsed_card = sgs.Card_Parse(str)

	return parsed_card
end

function sgs.ai_cardsview_valuable.qiji(self, class_name, player)
	if player:getHandcardNum()~=1 or player:getMark("qiji")>0 then
		return nil
	end

	if player:isCurrent() then
        if not player:isInMainPhase() then
            return nil
		end
    else
        for _,p in  sgs.qlist(player:getSiblings()) do
            if p:isCurrent() then
                if not p:isInMainPhase() then
                    return nil
				end
				break
            end
        end
    end

	local acard
	for _,c in sgs.qlist(player:getCards("hs"))do
				acard=c
	end
	local suit =acard:getSuitString()
	local number = acard:getNumberString()
	local card_id = acard:getEffectiveId()

	if class_name == "Peach" then
		local dying = player:getRoom():getCurrentDyingPlayer()
		if not dying  then return nil end

		return ("peach:qiji[%s:%s]=%d"):format(suit, number, card_id)
	end
	if class_name == "Jink" then
		return ("jink:qiji[%s:%s]=%d"):format(suit, number, card_id)
	end
	if class_name == "Slash" then
		return ("slash:qiji[%s:%s]=%d"):format(suit, number, card_id)
	end
	if class_name == "Nullification" then
		return ("nullification:qiji[%s:%s]=%d"):format(suit, number, card_id)
	end
end

--射命丸文
--[风神]
local fengshen_skill = {}
fengshen_skill.name = "fengshen"
table.insert(sgs.ai_skills, fengshen_skill)
function fengshen_skill.getTurnUseCard(self)
	if self.player:hasUsed("FengshenCard") then return nil end
	if self.player:isKongcheng() then return nil end
	local rcards = {}
	for _,c in sgs.qlist(self.player:getHandcards()) do
		if c:isRed() then
			table.insert(rcards,c)
		end
	end
	if #rcards==0 then return nil end
	self:sortByKeepValue(rcards)
	return sgs.Card_Parse("@FengshenCard=" .. rcards[1]:getEffectiveId())
end
sgs.ai_skill_use_func.FengshenCard = function(card, use, self)
		self:sort(self.enemies,"handcard")
		local targetsInAttackRange={}
		local targetsIn1={}
		local weaks={}
		local weaksIn1={}
		for _, p in ipairs(self.enemies) do
			if self.player:inMyAttackRange(p)  then
				if not self:getDamagedEffects(p, self.player) then

					local fakeDamage=sgs.DamageStruct()
					fakeDamage.card=nil
					fakeDamage.nature= sgs.DamageStruct_Normal
					fakeDamage.damage=1
					fakeDamage.from=self.player
					fakeDamage.to=p
					local fengshen_effect= self:touhouNeedAvoidAttack(fakeDamage,self.player, p)
					if   fengshen_effect then
						table.insert(targetsInAttackRange,p)

						if self.player:distanceTo(p) == 1 then
							table.insert(targetsIn1,p)
						end
						if self:isWeak(p) then
							table.insert(weaks,p)
							if self.player:distanceTo(p) == 1 then
								table.insert(weaksIn1,p)
							end
						end
					end
				end
			end
		end

		if #weaks>0 and #weaksIn1 ==0 then
			use.card = card
			if use.to then
				use.to:append(weaks[1])
				return
			end
		end
		if #targetsIn1>0 then
			use.card = card
			if use.to then
				for _,p in ipairs(targetsIn1) do
					use.to:append(p)
				end
				return
			end
		end
		if #targetsInAttackRange>0 then
			use.card = card
			if use.to then
				use.to:append(targetsInAttackRange[1])
				return
			end
		end
end
sgs.ai_cardneed.fengshen = function(to, card, self)
	if not self:willSkipPlayPhase(to) then
		return  card:isRed()
	end
end
sgs.fengshen_suit_value = {
	heart=4,
	diamond = 4
}
sgs.ai_card_intention.FengshenCard = 50
--use_priority can not be a function ????
sgs.ai_use_priority.FengshenCard = sgs.ai_use_priority.Slash+0.2
sgs.dynamic_value.damage_card.FengshenCard = true

sgs.ai_skill_cardask["@fengshen-discard"] = function(self, data, pattern, target)
	local fakeDamage=sgs.DamageStruct()
	fakeDamage.card=nil
	fakeDamage.nature= sgs.DamageStruct_Normal
	fakeDamage.damage=1
	fakeDamage.from=target
	fakeDamage.to=self.player
	if not self:touhouNeedAvoidAttack(fakeDamage,target,self.player) then
		return "."
	end
	if self:getDamagedEffects(self.player, target) then
		return "."
	end
	local to_discard= self:getCards("Slash")
	if #to_discard  ==0 then return nil end
	self:sortByUseValue(to_discard)
	if #to_discard>0 then
		return "$" .. to_discard[1]:getId()
	end
end
sgs.ai_need_damaged.fengshen = function(self, attacker, player)
	if player:isWounded() then return false end
	if self:willSkipPlayPhase(player) then return false end
	if attacker and self:isFriend(attacker, player)  then return false end
	if not player:hasSkill("fengsu") then return false end
	local star = self.room:findPlayerBySkillName("ganying")
	if star and not self:isFriend(star, player) then
		return false
	end
	for _,p in sgs.qlist(self.room:getOtherPlayers(player)) do
		if player:distanceTo(p) == 2 and self:isEnemy(p,player) then
			return true
		end
	end
	return false
end

--河城荷取
--[心伤]
local xinshang_skill = {}
xinshang_skill.name = "xinshang"
table.insert(sgs.ai_skills, xinshang_skill)
function xinshang_skill.getTurnUseCard(self)
	if self.player:hasUsed("XinshangCard") then return nil end
	return sgs.Card_Parse("@XinshangCard=.")
end
sgs.ai_skill_use_func.XinshangCard = function(card, use, self)
		self:sort(self.enemies,"handcard")
		targets={}
		for _, p in ipairs(self.enemies) do
			if not p:isKongcheng() then
				if not (self:touhouHandCardsFix(p) and p:getCards("e"):length()==0) then
					table.insert(targets,p)
				end
			end
		end
		if #targets >0 then
			use.card = card
			if use.to then
				use.to:append(targets[1])
				if use.to:length() >= 1 then return end
			end
		end
end
sgs.ai_skill_cardask["@xinshang-spadecard"] = function(self,data)
		local target=data:toPlayer()
		if not self:isFriend(target) and target:getHandcardNum()>=2 then return "." end
		local cards ={}
		for _,card in sgs.qlist(self.player:getCards("hs")) do
			if card:getSuit()==sgs.Card_Spade then
				table.insert(cards,card)
			end
		end
		if #cards==0 then return "." end
		self:sortByKeepValue(cards)
		return "$" .. cards[1]:getId()
end
sgs.ai_use_value.XinshangCard = sgs.ai_use_value.Dismantlement + 1
sgs.ai_use_priority.XinshangCard = sgs.ai_use_priority.Dismantlement + 1
sgs.ai_card_intention.XinshangCard = 50
--[迷彩]
sgs.ai_skill_invoke.micai =  true
sgs.ai_damageInflicted.micai =function(self, damage)
	if  damage.to:getHandcardNum() < damage.damage then
		--damage.damage = damage.to:getHandcardNum()
		damage.damage = damage.damage - 1
	end
	return damage
end

--键山雏
--[集厄]
sgs.ai_skill_invoke.jie = function(self,data)
	local damage = data:toDamage()

	local nature = damage.nature
	if damage.card then nature = self:touhouDamageNature(damage.card, damage.from, self.player) end
	--其实铁索问题上，存在各种需要细算伤害值的情况。目前对于这些情况暂时弃疗。
	--比如1. 自己穿藤甲时，其实要考虑铁索上队友多还是敌人多，算总伤害值。
	--2. 大家都是最后一滴血，谁先死谁后死。
	--3. 受伤人自己承受时，能减伤
	--4. 死欲中断
	if nature  ~= sgs.DamageStruct_Normal  then
		if self.player:isChained() and damage.to:isChained()  then
			return true
		end
	end

	if not self:isFriend(damage.to) then
		return false
	end

	local fakeDamage =  sgs.DamageStruct(damage.card, damage.from, self.player, damage.damage, nature)
	fakeDamage.transfer = true
	if  not self:touhouNeedAvoidAttack(fakeDamage, damage.from,self.player) then
		return true
	end

	local n1 = self:touhouDamage(damage,damage.from, damage.to).damage
	local n2 =  self:touhouDamage(fakeDamage,damage.from, self.player).damage
	local damageReduce = n1 - n2
	if damageReduce > 0 then
		return true
	elseif damageReduce < 0 then
		return false
	else
		return (self:isWeak(damage.to) and not self:isWeak(self.player))
			or not self.player:isWounded()
	end
	return false
end
sgs.ai_choicemade_filter.skillInvoke.jie = function(self, player, args, data)
	local damage = data:toDamage()
	local to=damage.to
	if  to  then
		if not (damage.nature  ~= sgs.DamageStruct_Normal  and player:isChained() and to:isChained())  then
			if args[#args] == "yes" then
				sgs.updateIntention(player, to, -50)
			end
		end
	end
end

function SmartAI:canJie(player)
	for _,p in sgs.qlist(self.room:getOtherPlayers(player)) do
		if self:isFriend(p, player) and p:hasSkill("jie") and p:getHp() > 1  then
			return true
		end
	end
	return false
end

--[流刑]
sgs.ai_skill_cardask["@liuxing"] = function(self,data)
	local blacks ={}
	for _, c in sgs.qlist(self.player:getCards("hs")) do
		if c:isBlack() then
			table.insert(blacks,c)
		end
	end
	if #blacks==0 then return "." end
	local current = self.room:getCurrent()
	if self:isEnemy(current) and self:touhouHpLocked(current) then
		return "."
	end
	self:sortByUseValue(blacks)
	return "$" .. blacks[1]:getId()
end

sgs.ai_skill_choice.liuxing = function(self, choices, data)
	local hina = data:toPlayer()
	if not self:isEnemy(hina) then return "recover" end
	if self:touhouHpLocked(self.player) or not self.player:isWounded() then
		return "losehp"
	end
	return "recover"
end
sgs.ai_choicemade_filter.skillChoice.liuxing = function(self, player, args, data)
	local hina  =  data:toPlayer()
	if hina then
		if args[#args] == "losehp" then
			sgs.updateIntention(player, hina, 50)
		end
	end
end

--SP高中生早苗
--[常识]
--[[function SmartAI:cautionChangshi()
	local sanae = self.room:findPlayerBySkillName("changshi")
	if sanae then return true end
	--local yukari = self.room:findPlayerBySkillName("xijian")
	--if yukari and not self:isFriend(yukari) then return true end
	return false
end]]
sgs.ai_skill_choice.changshi= function(self, choices, data)
	if choices:match("skillInvalid") then
		return "skillInvalid"
	end
	if choices:match("debuff") then
		local dummy_use = { isDummy = true, to = sgs.SPlayerList() }
		local card=sgs.cloneCard("alliance_feast", sgs.Card_NoSuit, 0)
		card:setSkillName("changshi")
		card:deleteLater()
		self:useTrickCard(card, dummy_use)
		if dummy_use.card then
			return "debuff"
		end
	end

	return "cancel"
end
--[纪念]
sgs.ai_skill_invoke.jinian = true

--犬走椛
--[守护]
sgs.ai_skill_playerchosen.shouhu = function(self, targets)
	local t = sgs.QList2Table(targets)
	self:sort(t,"hp",true)
	for _,p in ipairs(t) do
		if self:isFriend(p) then
			return p
		end
	end
	return nil
end

sgs.ai_playerchosen_intention.shouhu = -60
sgs.ai_no_playerchosen_intention.shouhu =function(self, from)
	local lord =self.room:getLord()
	if lord  and lord:isWounded()  and lord:getHp() < getBestHp(lord) and from:getHp() > lord:getHp() then
		sgs.updateIntention(from, lord, 10)
	end
end

--[哨戒]
sgs.ai_skill_invoke.shaojie = function(self, data)
	local current = data:toPlayer()
	if current then
		if not self:isFriend(current) then
			return true
		end
	else
		--local damage = data:toDamage() --data有两个类型
		return true
	end
	return false
end
sgs.ai_choicemade_filter.skillInvoke.shaojie = function(self, player, args, data)
	local current = data:toPlayer()
	if current then
		if args[#args] == "yes" then
			sgs.updateIntention(player, current, 20)
		end
	end
end

sgs.ai_damageInflicted.shaojie =function(self, damage)
	if damage.card  then

		local can = damage.card:hasFlag("showncards")
		if damage.from then
			for _, id in sgs.qlist(damage.from:getShownHandcards()) do
				local c = sgs.Sanguosha:getCard(id)
				if damage.card:getColor() == c:getColor() then
					can =true
					break
				end
			end
		end
		if can then
			damage.damage=0
		end
	end
	return damage
end

--[shaojie] External view: if the attacker has a shown handcard and this card has
-- the same color as one of them, hitting the shaojie holder is wasted (it gets prevented).
-- Same rule as ai_damageInflicted.shaojie: the card's color matches any shown handcard
-- of the player, or the card itself is a shown card.
-- So when picking Slash / damage-trick targets, mark that "wasted hit" as unprofitable
-- and skip the holder.
-- (Avoid only; no card-order combo that spends the same-color card first and comes back.)
local function shaojieBlock(self, from, to, card)
	if not to or to:isDead() then return false end
	if not to:hasSkill("shaojie") then return false end
	if self:isFriend(from, to) then return false end
	if not card then return false end
	if card:hasFlag("showncards") then return true end
	local suit = card:getColor()
	for _, id in sgs.qlist(from:getShownHandcards()) do
		local c = sgs.Sanguosha:getCard(id)
		if c and c:getColor() == suit then return true end
	end
	return false
end
sgs.ai_slash_prohibit.shaojie = function(self, from, to, card)
	return shaojieBlock(self, from, to, card)
end
sgs.ai_trick_prohibit.shaojie = function(self, from, to, card)
	if not self:touhouIsDamageCard(card) then return false end
	return shaojieBlock(self, from, to, card)
end
sgs.ai_damage_prohibit.shaojie = function(self, from, to, damage)
	if not damage or not damage.card then return false end
	return shaojieBlock(self, from, to, damage.card)
end

--秋穰子
--[丰穰]
local fengrang_skill = {}
fengrang_skill.name = "fengrang"
table.insert(sgs.ai_skills, fengrang_skill)
function fengrang_skill.getTurnUseCard(self)
	if self.player:hasUsed("FengrangCard") then return nil end
	local card=sgs.cloneCard("amazing_grace", sgs.Card_NoSuit, 0)
	card:setSkillName("fengrang")
	card:setShowSkill("fengrang")
	return card
end

--[收获]
sgs.ai_skill_invoke.shouhuo =  true

--秋静叶
--[寂寥]
function jiliaoParse(self, player)
	local effect =false
	if (self:hasSkills(sgs.lose_equip_skill, player) and  player:getCards("e"):length()>0)
	or self:needToThrowArmor(player) then
		effect =true
	end

	local ecards=player:getCards("e")
	if  ecards:length()>0 and player:hasSkills("chunxi|xingyun") then
		for _,c in sgs.qlist(ecards)do
			if c:getSuit()==sgs.Card_Heart then
				effect=true
				break
			end
		end
	end
	local candiscard = ecards:length()+player:getHandcardNum()>player:getMaxCards()
	return effect,candiscard
end
local jiliao_skill = {}
jiliao_skill.name = "jiliao"
table.insert(sgs.ai_skills, jiliao_skill)
function jiliao_skill.getTurnUseCard(self)
	if self.player:hasUsed("JiliaoCard") then return nil end
	return sgs.Card_Parse("@JiliaoCard=.")
end
sgs.ai_skill_use_func.JiliaoCard = function(card, use, self)
	self:sort(self.enemies,"handcard",true)
	local targets={}
	local tmp_targets={}
	for _, p in ipairs(self.enemies) do
		local prohibit, overflow = jiliaoParse(self, p)
		if overflow then
			if not prohibit then
				table.insert(targets,p)
			end
		else
			if p:getCards("e"):length()>0 and not prohibit then
				if self:isWeak(p) and (p:getArmor() or p:getDefensiveHorse()) then
					table.insert(targets,p)
				else
					table.insert(tmp_targets,p)
				end
			end
		end
	end
	for _, p in ipairs(self.friends_noself) do
		local effect = jiliaoParse(self, p)
		if effect then
			table.insert(targets,p)
		end
	end
	if #targets >0 then
		self:sort(targets,"value",true)
		use.card = card
		if use.to then
			use.to:append(targets[1])
			if use.to:length() >= 1 then return end
		end
	else
		if #tmp_targets >0 then
			self:sort(tmp_targets,"value",true)
			use.card = card
			if use.to then
				use.to:append(tmp_targets[1])
				if use.to:length() >= 1 then return end
			end
		end
	end
end
sgs.ai_skill_invoke.jiliao = function(self,data)
	--local strs = data:toStringList()
	--local name= (strs[1]:split(":"))[2]
	local target = data:toPlayer()
	--for _,p in sgs.qlist(self.room:getOtherPlayers(self.player)) do
	--	if p:objectName() == name then
	--		target=p
	--		break
	--	end
	--end
	if target and self:isEnemy(target) then
		return true
	end
	return false
end
sgs.ai_use_value.JiliaoCard = sgs.ai_use_value.Dismantlement + 1
sgs.ai_use_priority.JiliaoCard = sgs.ai_use_priority.Dismantlement + 1
sgs.ai_card_intention.JiliaoCard = function(self, card, from, tos)
	local effect  = jiliaoParse(self, tos[1])
	if not effect then
		sgs.updateIntentions(from, tos, 20)
	end
end
--[终焉]
sgs.ai_skill_invoke.zhongyan = function(self,data)
	local damage = data:toDamage()
	local target=damage.from
	local t=false

	local hp_after_damage=self.player:getHp()-damage.damage
	if  hp_after_damage<=0 then
		t=true
	end
	if self:isEnemy(target) then
		if t then
			return true
		end
		if self:touhouHpLocked(target) then
			return false
		elseif (target:getLostHp()>=2) then
			return true
		end
	end
	return false
end
sgs.ai_choicemade_filter.skillInvoke.zhongyan = function(self, player, args,data)
	local from=data:toDamage().from

	if from then
		if args[#args] == "yes" and from:getLostHp()>0 then
			sgs.updateIntention(player, from, 60)
		end
	end
end
sgs.ai_need_damaged.zhongyan = function(self, attacker, player)
	if player:getMark("@zhongyan") == 0  then return false end
	if not self:getDamageSource(attacker) then return false end
	if self:touhouHpLocked(attacker) then
		return false
	end

	if attacker:hasSkill("bumie") then return false end
	if  self:isEnemy(attacker,player) then
		if attacker:getLostHp()>= attacker:getHp()then
			return true
		end
	end
	return false
end
sgs.ai_slash_prohibit.zhongyan = function(self, from, to, card)
	if self:isFriend(from,to) then
		return false
	end
	if to:getMark("@zhongyan")==0 then return false end
	local callback=sgs.ai_damage_prohibit["zhongyan"]
	local damage = sgs.DamageStruct(card, from, to, 1, self:touhouDamageNature(card,from,to))
	return callback(self, from, to, damage)
end
sgs.ai_trick_prohibit.zhongyan = function(self, from, to, card)
	if self:isFriend(from,to) then
		return false
	end
	if to:getMark("@zhongyan")==0 then return false end
	if not self:touhouIsDamageCard(card) then return false end
	local callback=sgs.ai_damage_prohibit["zhongyan"]
	local damage = sgs.DamageStruct(card, from, to, 1, self:touhouDamageNature(card,from,to))
	return callback(self, from, to, damage)
end
sgs.ai_damage_prohibit.zhongyan = function(self, from, to, damage)
	if self:isFriend(from,to) then
		return false
	end
	if to:getMark("@zhongyan")==0 then return false end
	if self:touhouHpLocked(from) then
		return false
	end
	if (from:getLostHp()>=2 or from:getHp()<=1)  then
		local effect, willEffect = self:touhouDamageEffect(damage,from,to)
		if not effect then
			return true
		end
	end
	return false
end

--SP犬走椛
--[布局]
local buju_skill = {}
buju_skill.name = "buju"
table.insert(sgs.ai_skills, buju_skill)
function buju_skill.getTurnUseCard(self)
	if self.player:hasUsed("BujuCard") then return nil end
	--if ( self:willShowForAttack() or self:willShowForDefence())
	return sgs.Card_Parse("@BujuCard=.")
	--end
end
sgs.ai_skill_use_func.BujuCard = function(card, use, self)
	use.card=card
end
sgs.ai_use_value.BujuCard = 8
sgs.ai_use_priority.BujuCard = 7
sgs.ai_skill_discard.buju = function(self,discard_num, min_num)
	--local next_player = self.player:getNextAlive()
	local next_player =  self.room:nextPlayer(self.player)
	local judgeReasons = self:touhouGetJudges(next_player)
	local cards = self.player:getCards("hes")
	cards = sgs.QList2Table(cards)
	self:sortByKeepValue(cards)

	local to_discard, tmp  = {}, {} --tmp for_judge
	for _,reason in pairs (judgeReasons) do
		local fakeJudge = self:touhouBulidJudge(reason, next_player)
		if fakeJudge ~= nil then
			fakeJudge.card = cards[1]
			local judge_id = self:getRetrialCardId(cards, fakeJudge)
			if judge_id == - 1 then
				table.insert(tmp, fakeJudge.card:getEffectiveId())
				table.remove(cards, 1)
			else
				local newCard = sgs.Sanguosha:getCard(judge_id)
				table.insert(tmp, judge_id)
				table.removeOne(cards, newCard)
			end
		else
			table.insert(tmp, -1)
		end
		if #tmp >= discard_num then
			break
		end
	end

	for index, id in pairs (tmp) do
		if (id < 0) then
			table.insert(to_discard, cards[1]:getEffectiveId())
			table.remove(cards, 1)
		else
			table.insert(to_discard, id)
		end
	end

	if #to_discard < discard_num then
		for index, card in pairs (cards) do
			table.insert(to_discard, card:getEffectiveId())
			if (#to_discard >= discard_num) then break end
		end
	end

	return to_discard
end
sgs.ai_skill_invoke.buju = true

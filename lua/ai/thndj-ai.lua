--年代记SP妹红
--[死斗]
sgs.ai_skill_playerchosen.sidou = function(self, targets)
	if self.player:getHp()== 1 then
		return nil
	end

	local fakeDamage=sgs.DamageStruct()
	fakeDamage.nature= sgs.DamageStruct_Fire
	fakeDamage.damage=1
	fakeDamage.from = self.player
	fakeDamage.to = self.player
	local final_damage=self:touhouDamage(fakeDamage,self.player, self.player)
        local friend_damage = final_damage.damage
        local enemy_damage = 0
        if self.player:isChained() then
        	for _,p in sgs.qlist(self.room:getOtherPlayers(self.player)) do
				if p:isChained() then
					fakeDamage.to = p
					local tmp_damage=self:touhouDamage(fakeDamage,self.player, self.player)
					if self:isEnemy(p) then
						enemy_damage = enemy_damage  + tmp_damage.damage
					elseif self:isFriend(p) then
						friend_damage = friend_damage  + tmp_damage.damage
				end
            end
	    end
	end

	if friend_damage > enemy_damage and friend_damage >=2 then
		return nil
    end

	-- 优先帮队友拆掉身上的负面延时锦囊(乐/兵粮), 其次拆敌人的装备
	local wizard=self:invokeTouhouJudge()
	for _,p in sgs.qlist(targets) do
		if self:isFriend(p) and (p:containsTrick("indulgence") or p:containsTrick("supply_shortage")) then
			return p
		end
	end
	for _,p in sgs.qlist(targets) do
		if self:isEnemy(p) and (p:getEquip(1) or p:getEquip(2) or p:getEquip(3) or p:getEquip(4)) then
			return p
		end
	end
	for _,p in sgs.qlist(targets) do
		if not wizard and p:containsTrick("lightning") then
			return p
		end
	end
	return nil
end

-- 死斗意图: 弃敌人装备/正面延时锦囊 -> 偏敌意; 帮队友拆负面延时锦囊 -> 偏友好(动态)
sgs.ai_playerchosen_intention.sidou = function(self, from, to)
	sgs.updateIntention(from, to, self:isEnemy(to) and 30 or -20)
end
sgs.ai_skill_cardchosen.sidou = function(self, who, flags)
	local wizard=self:invokeTouhouJudge()
	if self:isFriend(who) then
		cards=who:getCards("j")
		cards = sgs.QList2Table(cards)
		if #cards>0 then
			return cards[1]
		end
	end
	if self:isEnemy(who) then
		cards=who:getCards("e")
		cards = sgs.QList2Table(cards)
		ecards={}
		for _,c in pairs (cards) do
			if not c:isKindOf("Weapon") then
				table.insert(ecards,c)
			end
		end
		if #ecards>0 then
			return ecards[1]
		end
	end
end
sgs.ai_choicemade_filter.cardChosen.sidou = sgs.ai_choicemade_filter.cardChosen.dismantlement

--[物语]
function SmartAI:findRealKiller(victim,damage)
	local mouko = self.room:getLord()
	if mouko and mouko:isAlive() and mouko:hasLordSkill("tymhwuyu") then
		return mouko
	end
	if damage then
		return damage.from
	else
		return nil
	end
end
sgs.ai_skillProperty.tymhwuyu = function(self)
	return "noKingdom"
end

--年代记SP辉夜
--[幻月]
sgs.ai_skill_invoke.huanyue = true
sgs.ai_skill_cardask["@huanyue-keep"] = function(self, data)
	return "$" .. self.player:getPile("huanyue_pile"):first()
end
sgs.ai_skill_cardask["@huanyue"] = function(self, data)
	local damage = data:toDamage()
	if self:isEnemy(damage.to) then
		return "$" .. self.player:getPile("huanyue_pile"):first()
	end
	return "."
end
sgs.ai_choicemade_filter.cardResponded["@huanyue"] = function(self, player, args, data)
	if args[#args] ~= "_nil_" then
		local target =data:toDamage().to
		if not target then return end
		sgs.updateIntention(player, target, 80)
	end
end
--[网购]
sgs.ai_skill_invoke.wanggou = true

--年代记SP紫
--[援护]
sgs.ai_skill_invoke.yuanhu = function(self,data)
	local source = self.player:getTag("yuanhu"):toPlayer()
	return source and self:isFriend(source)
end
sgs.ai_choicemade_filter.skillInvoke.yuanhu = function(self, player, args)
	local source = player:getTag("yuanhu"):toPlayer()
	if source and args[#args] == "yes" then
		sgs.updateIntention(player, source, -30)
	end
end

sgs.ai_skill_cardask["@yuanhu"] = function(self, data, pattern, target)
	local yukari = self.player:getTag("yuanhu_drawers"):toPlayer()
	if self:isFriend(yukari) then
		local handcards = sgs.QList2Table(self.player:getHandcards())
		if #handcards==0 then return "." end
		self:sortByUseValue(handcards)
		return "$" .. handcards[1]:getId()
	end
	return "."
end

sgs.ai_choicemade_filter.cardResponded["@yuanhu"] = function(self, player, args)
	local source = player:getTag("yuanhu_drawers"):toPlayer()
	if source and args[#args] == "yes" then
		sgs.updateIntention(player, source, -30)
	end
end

sgs.ai_skill_discard.yuanhu = function(self,discard_num, min_num)
	local target = self.player:getTag("yuanhu_target"):toPlayer()
	local to_discard = {}
	if not target or not self:isFriend(target) then return to_discard end

	local toGive, allcards = {}, {}
	local keep
	for _, card in sgs.qlist(self.player:getCards("hs")) do
		if not keep and (isCard("Jink", card, self.player) or isCard("Analeptic", card, self.player)) then
			keep = true
		else
			table.insert(toGive, card)
		end
		table.insert(allcards, card)
	end
	local cards = #toGive > 0 and toGive or allcards
	self:sortByKeepValue(cards, true)
	table.insert(to_discard, cards[1]:getId())
	--默认分配一张 其他情况暂时不计
	return to_discard
end
sgs.ai_choicemade_filter.cardExchange.yuanhu = function(self, player, args)
	local target = player:getTag("yuanhu_target"):toPlayer()
	if target and args[#args] ~= "_nil_" then
		sgs.updateIntention(player, target, -30)
	end
end

--年代记SP妖梦
--[魂魄]
local hunpo_skill = {}
hunpo_skill.name = "hunpo"
table.insert(sgs.ai_skills, hunpo_skill)
function hunpo_skill.getTurnUseCard(self)
	if self.player:getMaxHp()>= 4 then return nil end
	if self.player:isNude() then return nil end
	local cards={}
	if self:getOverflow() >0 then
		cards= sgs.QList2Table(self.player:getHandcards())
	else
		cards= sgs.QList2Table(self.player:getCards("hes"))
	end
	self:sortByKeepValue(cards)
	if #cards>0 then
		return sgs.Card_Parse("@HunpoCard="..cards[1]:getId())
	end
	return nil
end
sgs.ai_skill_use_func.HunpoCard = function(card, use, self)
	use.card=card
end

--[反击]
sgs.ai_skill_invoke.fanji = function(self,data)
	local target=self.player:getTag("fanji_damage"):toDamage().from
	local buff =self.player:getTag("fanji_damage"):toDamage().to
	if target and buff then
		if self:isEnemy(target) then
			if buff:objectName()==self.player:objectName() then
				return true
			else
				if self.player:getMaxHp()>=self.player:getHp() then
					return true
				end
			end
		end
	end
	return false
end
sgs.ai_skill_choice.fanji= function(self, choices, data)
	if self.player:isWounded() then
		return "maxhp"
	end
	return "hp"
end

--年代记SP玛艾露贝莉
--[裂隙]
sgs.ai_skill_use["@@liexi"] = function(self, prompt)
	local dummy_use = { isDummy = true, to = sgs.SPlayerList() }
	local card=sgs.cloneCard("slash", sgs.Card_NoSuit, 0)
	card:setSkillName("liexi")
	local target

	self:useBasicCard(card, dummy_use)
	if not dummy_use.card then return false end
	if dummy_use.to:isEmpty() then
		return "."
	else
		local target_objectname = {}

		for _, p in sgs.qlist(dummy_use.to) do
			if self:isEnemy(p) then
				table.insert(target_objectname, p:objectName())
				target=p
				break
			end
		end

		if #target_objectname>0 then
			return dummy_use.card:toString() .. "->" .. table.concat(target_objectname, "+")
		end
	end
	return "."
end


-- 意图: 裂隙/梦违(替目标接杀)偏友好; 忧乐偏友好; 药理随牌走
sgs.ai_playerchosen_intention.liexi = function(self, from, to)
	sgs.updateIntention(from, to, self:isEnemy(to) and 20 or -20)
end
sgs.ai_playerchosen_intention.mengwei = function(self, from, to)
	sgs.updateIntention(from, to, self:isEnemy(to) and 20 or -20)
end
sgs.ai_playerchosen_intention.youle = function(self, from, to)
	sgs.updateIntention(from, to, self:isEnemy(to) and 30 or -20)
end
sgs.ai_playerchosen_intention.yaolibasic = function(self, from, to)
	sgs.updateIntention(from, to, self:isEnemy(to) and 20 or -20)
end
sgs.ai_skill_playerchosen.liexi = function(self, targets)
	local use = self.room:getTag("liexi_extra"):toCardUse()
	for _,p in sgs.qlist(targets) do
		if self:isFriend(p) and not self:slashIsEffective(use.card, p, use.from) then
			return p
		end
	end
	return targets:first()
end
sgs.ai_skill_invoke.liexi_extra = function(self,data)
	local use = self.room:getTag("liexi_extra"):toCardUse()
	if (use.from and self:isFriend(use.from)) then
		if not self:slashIsEffective(use.card, self.player, use.from) then
			return true
		end
		if  self:getCardsNum("Jink") > 0  then return true end
	end
	return false
end
--[梦违]
sgs.ai_skill_playerchosen.mengwei = function(self, targets)
	local use = self.room:getTag("mengwei_extra"):toCardUse()
	for _,p in sgs.qlist(targets) do
		if self:playerGetRound(p) <= self:playerGetRound(self.player) and self:isFriend(p) then
			if not self:slashIsEffective(use.card, p, use.from) then
				return p
			end
			if  self:getCardsNum("Jink") > 0  then return p end
		end
	end
	return targets:first()
end
sgs.ai_skill_invoke.mengwei_extra = function(self,data)
	local use = self.room:getTag("mengwei_extra"):toCardUse()
	local source
	for _,p in sgs.qlist(use.to) do
		if p:hasSkill("mengwei") then
			source = p
			break
		end
	end
	if (source and self:isFriend(source)) then
		if not self:slashIsEffective(use.card, self.player, use.from) then
			return true
		end
		if  self:getCardsNum("Jink") > 0  then return true end
		if self:playerGetRound(self.player) >= self:playerGetRound(source) then return true end
	end
	return false
end

sgs.ai_skill_invoke.zaiwu = function(self,data)
	local target = self.player:getTag("zaiwu"):toPlayer()
	if not target then return false end
	local plus = self.player:getHp() > target:getHp()
	if plus then
		return self:isFriend(target)
	end
	return self:isEnemy(target)
end
sgs.ai_choicemade_filter.skillInvoke.zaiwu = function(self, player, args)
	local target = player:getTag("zaiwu"):toPlayer()
	if target  then
		local plus = player:getHp() > target:getHp()
		if plus and args[#args] == "yes" then
			sgs.updateIntention(player, target, -30)
		elseif not plus and args[#args] == "yes" then
			sgs.updateIntention(player, target, 50)
		end
	end
end

--年代记SP莲子
-- 考虑神灵梦 连着为啥要亮将解开
sgs.ai_skill_invoke.liangzi = function(self)
	return not self.player:isChained()
end

--年代记SP早苗
--[修补]
sgs.ai_skill_cardask["@xiubu-self"] = function(self, data)
	if sgs.ai_skill_invoke.xiubu(self, data) then
		local dis = self:askForDiscard("Dummy", 1, 1, false, false)
		return tostring(dis[1])
	end
end

sgs.ai_skill_invoke.xiubu =function(self,data)
	local target = data:toPlayer()
	if not target then return false end
	if self:isEnemy(target) then
		if target:getHandcardNum() <= 1 or target:getHp() ==1 then
			return true
		end
	elseif self:isFriend(target) then
		if target:getHandcardNum() >3 and target:getHp() > 1 then
			return true
		end
	end
	return false
end
sgs.ai_choicemade_filter.skillInvoke.xiubu = function(self, player, args)
	local target = self.room:getCurrent()
	if target and target:getHandcardNum() <= 1 and args[#args] == "yes" then
		sgs.updateIntention(player, target, 50)
	end
end

sgs.ai_cardneed.xiubu = function(to, card, self)
	if not self:willSkipPlayPhase(to) then
		return  (not to:getWeapon() and  getCardsNum("Weapon",to,self.player)<1 and card:isKindOf("Weapon"))
		or (not to:getOffensiveHorse() and  getCardsNum("OffensiveHorse",to,self.player)<1 and card:isKindOf("OffensiveHorse"))
	end
end

--年代记SP文
--[机能]
sgs.ai_skill_invoke.jineng =function(self,data)
	--if not self:invokeTouhouJudge() then return false end
	return true
end
local jineng_skill = {}
jineng_skill.name = "jineng"
table.insert(sgs.ai_skills, jineng_skill)
jineng_skill.getTurnUseCard = function(self)

	local current = self.room:getCurrent()
	if not current or current:isDead() or current:getPhase() == sgs.Player_NotActive then return end

	local ids = self.player:getPile("jinengPile")
	local spade, heart, club, diamond -- = {}, {}, {}, {}
	local jinengCards = {}
	for _, id in sgs.qlist(ids) do
		local forbid
		local c = sgs.Sanguosha:getCard(id)
		local suit = c:getSuit()
		if  suit == sgs.Card_Spade then
			forbid = sgs.cloneCard("slash")
		elseif suit == sgs.Card_Club then
			forbid = sgs.cloneCard("known_both")
		elseif suit == sgs.Card_Diamond then
			forbid = sgs.cloneCard("analeptic")
		end

		if forbid then
			forbid:addSubcard(c)
			forbid:setSkillName("jineng")
			if not self.player:isLocked(forbid)  then
				table.insert(jinengCards,forbid)
			end
		end
	end

	self:sortByUseValue(jinengCards, false)
	for _,jinengCard in pairs (jinengCards) do
		local dummyuse = { isDummy = true }
		if jinengCard:isKindOf("BasicCard") then
			self:useBasicCard(jinengCard, dummyuse)
		else
			self:useTrickCard(jinengCard, dummyuse)
		end

		if dummyuse.card then
			local suit = jinengCard:getSuitString()
			local number = jinengCard:getNumberString()
			local card_id = jinengCard:getEffectiveId()
			local jineng_str = (jinengCard:objectName() .. ":jineng[%s:%s]=%d"):format(suit, number, card_id)
			local jineng_card = sgs.Card_Parse(jineng_str)

			assert(jineng_card)
			if (jinengCard:isKindOf("KnownBoth")) then--known_both
				jineng_card:setCanRecast(false)
			end
			return jineng_card
		end
	end

	return nil
end
function sgs.ai_cardsview_valuable.jineng(self, class_name, player)
	if (sgs.Sanguosha:getCurrentCardUseReason() == sgs.CardUseStruct_CARD_USE_REASON_UNKNOWN) then
		return nil
	end

	local ids = self.player:getPile("jinengPile")
	local spade, heart, club, diamond -- = {}, {}, {}, {}

	for _, id in sgs.qlist(ids) do
		local c = sgs.Sanguosha:getCard(id)
		local suit = c:getSuit()
		if  suit == sgs.Card_Spade then
			spade =  c
		elseif suit == sgs.Card_Heart then
			heart = c
		elseif suit == sgs.Card_Diamond then
			diamond = c
		end
	end

	local cardname, card
	if self:touhouClassMatch(class_name, "Analeptic") then
		card = diamond
		cardname = "analeptic"
	elseif self:touhouClassMatch(class_name, "Jink") then
		card = heart
		cardname = "jink"
	--elseif self:touhouClassMatch(class_name, "KnownBoth")  then
	elseif self:touhouClassMatch(class_name, "Slash") then
		card = spade
		cardname = "slash"
	end

	if not card then return nil end

	local suit = card:getSuitString()
	local number = card:getNumberString()
	local card_id = card:getEffectiveId()
	return (cardname .. ":jineng[%s:%s]=%d"):format(suit, number, card_id)

end
--[快报]
sgs.ai_skill_invoke.kuaibao =function(self,data)
	local current = self.room:getCurrent()
	if self:isEnemy(current) and not self:needToLoseHp(current, self.player, false, false) then
		return true
	end
	return false
end

--年代记SP天子
--[忧乐]
-- 忧乐："一名角色的非额外回合结束时，若你于此回合内造成或受到过伤害，你可以弃置一名此回合内未造成过伤害的角色有牌区域各一张牌，令其获得一个额外的回合，然后若此次你仅弃置了其他角色一张牌，你失去1点体力。"
--忧乐：选择发动技能的目标 @todo:sort targets
sgs.ai_skill_playerchosen.youle = function(self, targets)
	for _,t in sgs.qlist(targets) do
		if self:isFriend(t) then
			local num = 0
			if t:getHandcardNum() > 0 then num = num + 1 end
			if not t:getEquips():isEmpty() then num = num + 1 end
			if t:containsTrick("supply_shortage") or t:containsTrick("indulgence") then
				if (not self:isWeak(self.player)) or num >= 1 then return t end
			end
		end
	end
	for _,t in sgs.qlist(targets) do
		if self:isEnemy(t) then
			local num = 0
			if t:getHandcardNum() > 0 then num = num + 1 end
			if not t:getEquips():isEmpty() then num = num + 1 end
			if t:containsTrick("spring_breath") or t:containsTrick("saving_energy") then
				if num >= 1 then return t end
			elseif t:getJudgingArea():isEmpty() then
				if num > 1 then return t end
			end
		end
	end
	return nil
end

-- 忧乐：选择牌
-- 直接用默认AI算了，默认AI反正也会拆乐兵电

--年代记SP永琳
local yaoliCardType = function(originalCard)
	card = originalCard
	if type(originalCard) == "number" then card = sgs.Sanguosha:getCard(originalCard) end
	-- 1：基本 2：非延时锦囊 3：装备
	if card:getTypeId() == sgs.Card_TypeBasic then return 1 end
	if card:isNDTrick() then return 2 end
	if card:getTypeId() == sgs.Card_TypeEquip then return 3 end
	-- nil: 延时锦囊
end
sgs.ai_event_callback[sgs.EventPhaseStart].yaoli = function(self, player)
	if player:getPhase() == sgs.Player_Play then
		sgs.ai_use_priority.YaoliCard = 6
	end
end
local yaoli_attach_skill = {}
yaoli_attach_skill.name = "yaoli_attach"
table.insert(sgs.ai_skills, yaoli_attach_skill)
yaoli_attach_skill.getTurnUseCard = function(self)
	local discard
	if self.player:isWounded() and self.player:getArmor() and self.player:getArmor():isKindOf("SliverLion") then
		discard = self.player:getArmor()
	end
	if not discard then
		local cards = self.player:getHandcards()
		local cards_without_peach = {}
		local cards_sort = {{}, {}, {}}
		for _, card in sgs.qlist(cards) do
			if not card:isKindOf("Peach") then
				local cardType = yaoliCardType(card)
				if cardType then table.insert(cards_sort[cardType], card) end
				table.insert(cards_without_peach, card)
			end
		end

		-- 延时锦囊太厉害了，摸三张呢
		-- 基本牌比较多，容易触发，但是也是效果最不靠谱的（桃除外）
		-- 普通锦囊如果priority低的话，可能不如药理扔了好
		-- 如果简单考虑的话，普通锦囊 / 基本 / 装备吧（懒）
		-- 自己是永林的话，至少有三张同类型牌才值得发动药理，否则药理获得了效果，回来连用的牌都没有，亏炸
		local priority = {2, 1, 3}
		for _, prio in ipairs(priority) do
			local collection = cards_sort[prio]
			if #collection > 1 then
				self:sortByUseValue(collection, true)
				discard = collection[1]
				break
			end
		end

		-- 因为ai使用YaoliCard的目标一定是队友（ai_skill_use_func中有判断），为了能让队友制衡一张，扔牌肯定不亏
		if not discard then
			-- 最后再扔
			sgs.ai_use_priority.YaoliCard = 0
			self:sortByKeepValue(cards_without_peach, true)
			discard = cards_without_peach[1]
		end
	end
	return discard and sgs.Card_Parse("@YaoliCard=" .. tostring(discard:getEffectiveId()))
end
sgs.ai_skill_use_func.YaoliCard = function(card, use, self)
	local eirin
	for _, p in sgs.qlist(self.room:getAllPlayers()) do
		if (p:objectName() == self.player:objectName() or self:isFriend(p)) and p:hasSkill("yaoli") and not p:hasFlag("yaoliselected") then
			if eirin then
				-- 目前状态下不可能
				return
			end
			eirin = p
			break
		end
	end

	if not eirin then return end
	local effects = (self.player:getMark("yaolieffect1") > 0 and not self.player:hasFlag("yaolieffect1")) or
					(self.player:getMark("yaolieffect2") > 0 and not self.player:hasFlag("yaolieffect2")) or
					(self.player:getMark("yaolieffect3") > 0 and not self.player:hasFlag("yaolieffect3"))

	if effects then
		-- 有没用完的药理，先用完了再发动下一个
		return
	end

	use.card = card
	if use.to then use.to:append(eirin) end
end

local yaoli_lasteffect
sgs.ai_skill_invoke["yaoli_draw"] = function(self, data)
	yaoli_lasteffect = data:toCardEffect()
	local from = yaoli_lasteffect.from

	-- 如果是队友，发动就完事了，之后再想扔什么牌
	if (from:objectName() == self.player:objectName()) or self:isFriend(from) then return true end

	-- 如果不是，要判断自己手头有没有能扔的，没啥用的，和原牌类型不同的牌。
	-- 如果有能扔的没啥用的牌，就扔

	local id = yaoli_lasteffect.card:getSubcards():first()
	local discardedType = yaoliCardType(id)

	-- 优先度：装备区白银狮子
	-- 手牌非桃
	if self.player:getArmor() and self.player:getArmor():isKindOf("SilverLion") and (discardedType ~= 3) then
		return true
	end

	local cards = self.player:getHandcards()
	local cards_without_peach = {}
	for _, card in sgs.qlist(cards) do
		if not card:isKindOf("Peach") then
			local cardType = yaoliCardType(card)
			if cardType ~= discardedType then
				table.insert(cards_without_peach, card)
			end
		end
	end

	if #cards_without_peach > 0 then
		self:sortByKeepValue(cards_without_peach, true)
		if self:getKeepValue(cards_without_peach[1]) >= sgs.ai_keep_value.Slash then return false end
		return true
	end
end
sgs.ai_skill_cardask["@yaoli-discard"] = function(self, data)
	local from = yaoli_lasteffect.from

	local isfriend = function() return self.player:objectName() == from:objectName() or  self:isFriend(from) end
	local isenemy  = function() return self.player:objectName() ~= from:objectName() and self:isEnemy (from) end

	local id = yaoli_lasteffect.card:getSubcards():first()
	local discardedType = yaoliCardType(id)

	if self.player:getArmor() and self.player:getArmor():isKindOf("SilverLion") and ((isfriend() and discardedType == 3) or (isenemy() and discardedType ~= 3)) then
		return "$" .. tostring(self.player:getArmor():getEffectiveId())
	end

	local cards = self.player:getHandcards()
	local cards_without_peach = {}
	for _, card in sgs.qlist(cards) do
		if not card:isKindOf("Peach") then
			local cardType = yaoliCardType(card)
			if ((isfriend() and discardedType == cardType) or (isenemy() and discardedType ~= cardType)) then
				table.insert(cards_without_peach, card)
			end
		end
	end

	if #cards_without_peach > 0 then
		if self.player:hasSkill("yaoli")  then
			self:sortByUseValue(cards_without_peach, true)
		else
			self:sortByKeepValue(cards_without_peach, true)
		end
		return "$" .. tostring(cards_without_peach[1]:getEffectiveId())
	end

	-- 砸锅卖铁也得拿出来一张牌。。。。
	return "$" .. tostring(self.player:getCards("hes"):first():getEffectiveId())
end
sgs.ai_choicemade_filter.cardResponded["@yaoli-discard"] = function(self, player, args, data)
	local effect = data:toCardEffect()
	local card = sgs.Sanguosha:getCard(effect.card:getEffectiveId())
	local from = effect.from
	local discarded = string.sub(args[#args], 2, -2)
	local intention
	local discardedcard = sgs.Card_Parse(discarded)
	if discardedcard then
		discardedcard = sgs.Sanguosha:getCard(discardedcard:getEffectiveId())
		intention = ((card:getTypeId() == discardedcard:getTypeId()) and -30 or 50)
	end
	if intention then
		sgs.updateIntention(player, effect.from, intention)
	end
end

sgs.ai_skill_playerchosen.yaolibasic = function(self, targets)
	local canadd, cancancel = {}

	local use = self.player:getTag("yaolibasic"):toCardUse()
	cancancel = sgs.QList2Table(use.to)
	for _, target in sgs.qlist(targets) do
		local flag = false
		for _, c in ipairs(cancancel) do
			if target:objectName() == c:objectName() then
				flag = true
				break
			end
		end
		if not flag then table.insert(canadd, target) end
	end

	-- canadd 是可以添加的目标

	-- 添加目标原则？每个牌可能不一样，暂时先。。。
	-- 源码耦合，让牌可以多选择一个目标，让默认AI尝试着用一用
	use.card:setFlags("yaoli_Fsu0413AiHelperDoNotRemoveThisSkillIsToComplicatedOhMyGod")
	local dummyuse = { to = sgs.SPlayerList(), isDummy = true }
	self:useCardByClassName(use.card, dummyuse)
	use.card:setFlags("-yaoli_Fsu0413AiHelperDoNotRemoveThisSkillIsToComplicatedOhMyGod")
	-- 然后看看AI默认使用这张牌有没有增加的目标。如果有的话，就直接增加。如果没有的话，就随缘了
	if dummyuse.card then
		for _, target in sgs.qlist(dummyuse.to) do
			local flag = false
			for _, add in ipairs(canadd) do
				if target:objectName() == add:objectName() then
					flag = true
					break
				end
			end
			if flag then
				return target
			end
		end
	end

	-- 随缘啦
	return targets:first()
end
